#pragma once

#include <chrono>
#include <string>
#include <cstdint>

namespace chainlink_mirror {

enum class ExchangeId : uint8_t {
    BINANCE = 0,
    COINBASE = 1,
    KRAKEN = 2,
    OKX = 3,
    BYBIT = 4,
    BITSTAMP = 5,
    COUNT = 6
};

inline const char* exchange_name(ExchangeId id) {
    switch (id) {
        case ExchangeId::BINANCE: return "Binance";
        case ExchangeId::COINBASE: return "Coinbase";
        case ExchangeId::KRAKEN: return "Kraken";
        case ExchangeId::OKX: return "OKX";
        case ExchangeId::BYBIT: return "Bybit";
        case ExchangeId::BITSTAMP: return "Bitstamp";
        default: return "Unknown";
    }
}

inline bool is_usdt_pair(ExchangeId id) {
    return id == ExchangeId::BINANCE ||
           id == ExchangeId::OKX ||
           id == ExchangeId::BYBIT;
}

using Clock = std::chrono::steady_clock;
using TimePoint = std::chrono::steady_clock::time_point;
using SystemClock = std::chrono::system_clock;
using SystemTimePoint = std::chrono::system_clock::time_point;

struct PriceUpdate {
    double price;
    TimePoint timestamp;
    ExchangeId source;

    PriceUpdate() : price(0.0), timestamp(Clock::now()), source(ExchangeId::BINANCE) {}

    PriceUpdate(double p, ExchangeId src)
        : price(p), timestamp(Clock::now()), source(src) {}

    int64_t age_ms() const {
        auto now = Clock::now();
        return std::chrono::duration_cast<std::chrono::milliseconds>(now - timestamp).count();
    }
};

struct ChainlinkPrice {
    double price;
    SystemTimePoint timestamp;
    std::string symbol;

    ChainlinkPrice() : price(0.0), timestamp(SystemClock::now()), symbol("btc/usd") {}

    ChainlinkPrice(double p, const std::string& sym = "btc/usd")
        : price(p), timestamp(SystemClock::now()), symbol(sym) {}
};

struct ComparisonResult {
    double mirror_price;
    double chainlink_price;
    double similarity_percent;
    int64_t lead_time_ms;
    SystemTimePoint timestamp;
};

}

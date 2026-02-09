# Chainlink Oracle Price Mirror

A real-time price aggregation system that connects to 6 major cryptocurrency exchanges simultaneously, computes a weighted average BTC price, and compares it against Chainlink oracle price feeds on Polymarket. Built in C++20 with fully asynchronous I/O.

## How It Works

The system connects to Binance, Coinbase, Kraken, OKX, Bybit, and Bitstamp via WebSocket, aggregates their BTC/USD prices into a single reference price, and compares it against the Chainlink oracle price reported on Polymarket. It computes similarity percentage, hit rate, and lead time metrics.

## Architecture

Uses CRTP (Curiously Recurring Template Pattern) for exchange clients. Each exchange is a thin (~20 line) specialization of a fully-featured base class that handles WebSocket lifecycle, SSL/TLS, reconnection with exponential backoff, and ping/pong keepalive.

```
src/
  core/         - Types, config, logger
  exchanges/    - Exchange WebSocket clients (CRTP specializations)
    binance.cpp, coinbase.cpp, kraken.cpp, okx.cpp, bybit.cpp, bitstamp.cpp
  price/        - Price aggregator and comparator
  polymarket/   - Polymarket Chainlink price feed client
include/
  json.hpp      - JSON parser (nlohmann single-header)
```

## Features

- Simultaneous WebSocket connections to 6 exchanges
- CRTP-based exchange architecture (zero virtual dispatch overhead)
- Fully asynchronous I/O with Boost.Asio
- Automatic reconnection with exponential backoff
- SSL/TLS with SNI support
- Price aggregation with statistical comparison metrics
- Configurable logging levels

## Tech Stack

C++20, Boost.Beast, Boost.Asio, OpenSSL, nlohmann/json

## Building

```bash
make          # Build with -O3 -march=native -flto
make debug    # Build with debug symbols
make clean    # Clean build artifacts
```

## Usage

```bash
./chainlink_mirror       # Normal mode
./chainlink_mirror -d    # Debug logging
```

## License

MIT

#pragma once

#include <array>
#include <optional>
#include <vector>
#include <algorithm>
#include <cmath>
#include <mutex>
#include <functional>

#include "core/types.hpp"
#include "core/config.hpp"
#include "core/logger.hpp"

namespace chainlink_mirror {

using MedianCallback = std::function<void(double)>;

class PriceAggregator {
public:
    PriceAggregator() = default;

    void set_callback(MedianCallback cb) {
        callback_ = std::move(cb);
    }

    void update(ExchangeId id, double price) {
        std::lock_guard<std::mutex> lock(mutex_);

        auto idx = static_cast<size_t>(id);
        if (idx >= prices_.size()) return;

        bool first_price = !prices_[idx].has_value();
        prices_[idx] = PriceUpdate(price, id);

        if (first_price) {
            LOG_INFO(exchange_name(id), ": First price $", price);
        }

        auto median = calculate_median_internal();
        if (median.has_value() && callback_) {
            callback_(median.value());
        }
    }

    std::optional<double> get_median() {
        std::lock_guard<std::mutex> lock(mutex_);
        return calculate_median_internal();
    }

    std::optional<double> get_price(ExchangeId id) const {
        auto idx = static_cast<size_t>(id);
        if (idx >= prices_.size() || !prices_[idx].has_value()) return std::nullopt;
        return prices_[idx]->price;
    }

    int active_sources() const {
        int count = 0;
        for (const auto& p : prices_) {
            if (p.has_value() && p->age_ms() < config::STALE_PRICE_MS) {
                ++count;
            }
        }
        return count;
    }

private:
    std::optional<double> calculate_median_internal() {
        std::vector<double> valid_prices;
        valid_prices.reserve(static_cast<size_t>(ExchangeId::COUNT));

        for (const auto& p : prices_) {
            if (!p.has_value()) continue;
            if (p->age_ms() > config::STALE_PRICE_MS) continue;

            double price = p->price;

            if (is_usdt_pair(p->source)) {
                price *= (1.0 - config::USDT_USD_SPREAD);
            }

            valid_prices.push_back(price);
        }

        if (valid_prices.size() < 2) return std::nullopt;

        valid_prices = filter_outliers(valid_prices);

        if (valid_prices.empty()) return std::nullopt;

        std::sort(valid_prices.begin(), valid_prices.end());

        size_t n = valid_prices.size();
        double median;
        if (n % 2 == 0) {
            median = (valid_prices[n/2 - 1] + valid_prices[n/2]) / 2.0;
        } else {
            median = valid_prices[n/2];
        }

        double factor = std::pow(10.0, config::PRICE_DECIMALS);
        median = std::round(median * factor) / factor;

        return median;
    }

    std::vector<double> filter_outliers(const std::vector<double>& prices) {
        if (prices.size() < 3) return prices;

        double sum = 0.0;
        for (double p : prices) sum += p;
        double mean = sum / prices.size();

        double sq_sum = 0.0;
        for (double p : prices) {
            double diff = p - mean;
            sq_sum += diff * diff;
        }
        double std_dev = std::sqrt(sq_sum / prices.size());

        if (std_dev < 0.01) return prices;

        std::vector<double> filtered;
        filtered.reserve(prices.size());

        for (double p : prices) {
            double z_score = std::abs(p - mean) / std_dev;
            if (z_score <= config::OUTLIER_STD_DEVS) {
                filtered.push_back(p);
            }
        }

        return filtered.empty() ? prices : filtered;
    }

    std::array<std::optional<PriceUpdate>, static_cast<size_t>(ExchangeId::COUNT)> prices_;
    std::mutex mutex_;
    MedianCallback callback_;
};

}

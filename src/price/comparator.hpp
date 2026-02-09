#pragma once

#include <deque>
#include <mutex>
#include <cmath>
#include <iomanip>
#include <sstream>

#include "core/types.hpp"
#include "core/logger.hpp"

namespace chainlink_mirror {

class Comparator {
public:
    Comparator() = default;

    void set_mirror_price(double price) {
        std::lock_guard<std::mutex> lock(mutex_);
        last_mirror_price_ = price;
        last_mirror_time_ = Clock::now();
    }

    void set_chainlink_price(double price) {
        std::lock_guard<std::mutex> lock(mutex_);
        last_chainlink_price_ = price;
        last_chainlink_time_ = Clock::now();

        if (last_mirror_price_ > 0.0) {
            compare_and_log();
        }
    }

    struct Stats {
        double avg_similarity;
        double hit_rate;
        int64_t avg_lead_time_ms;
        size_t sample_count;
    };

    Stats get_stats() const {
        std::lock_guard<std::mutex> lock(mutex_);
        if (samples_.empty()) {
            return {0.0, 0.0, 0, 0};
        }

        double sum_sim = 0.0;
        int64_t sum_lead = 0;
        int hits = 0;

        for (const auto& s : samples_) {
            sum_sim += s.similarity;
            sum_lead += s.lead_time_ms;
            if (s.similarity >= 99.0) ++hits;
        }

        return {
            sum_sim / samples_.size(),
            100.0 * hits / samples_.size(),
            sum_lead / static_cast<int64_t>(samples_.size()),
            samples_.size()
        };
    }

private:
    void compare_and_log() {
        double diff = std::abs(last_mirror_price_ - last_chainlink_price_);
        double similarity = 100.0 * (1.0 - diff / last_chainlink_price_);

        auto lead_time = std::chrono::duration_cast<std::chrono::milliseconds>(
            last_chainlink_time_ - last_mirror_time_);

        Sample sample{similarity, lead_time.count()};
        samples_.push_back(sample);

        if (samples_.size() > MAX_SAMPLES) {
            samples_.pop_front();
        }

        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2);
        oss << "Mirror: $" << last_mirror_price_
            << " | Chainlink: $" << last_chainlink_price_
            << " | Similarity: " << similarity << "%"
            << " | Lead: " << (lead_time.count() > 0 ? "+" : "") << lead_time.count() << "ms";

        if (similarity >= 99.9) {
            LOG_INFO(oss.str());
        } else if (similarity >= 99.0) {
            LOG_WARN(oss.str());
        } else {
            LOG_ERROR(oss.str());
        }
    }

    struct Sample {
        double similarity;
        int64_t lead_time_ms;
    };

    static constexpr size_t MAX_SAMPLES = 1000;

    double last_mirror_price_ = 0.0;
    double last_chainlink_price_ = 0.0;
    TimePoint last_mirror_time_;
    TimePoint last_chainlink_time_;
    std::deque<Sample> samples_;
    mutable std::mutex mutex_;
};

}

/**
 * @file clock.hpp
 * @brief Time interface for Layer 2 Validator
 * 
 * Provides monotonic time for state freshness checking and audit trails.
 * Abstracted to allow testing with synthetic time and real deployment with system time.
 */

#pragma once

#include <cstdint>
#include <memory>

namespace cfr_validator {

/**
 * @brief Abstract clock interface
 * 
 * All time measurements must use a consistent, monotonic clock basis.
 * This interface allows:
 * - Testing with synthetic time (deterministic)
 * - Deployment with system clock
 * - Migration between time sources without code changes
 */
class Clock {
public:
    virtual ~Clock() = default;
    
    /**
     * @brief Get current time in milliseconds
     * @return Milliseconds since epoch (monotonic, never decreases)
     */
    virtual std::uint64_t now_ms() const = 0;
    
    /**
     * @brief Get current time in seconds
     * @return Seconds since epoch (monotonic, never decreases)
     */
    virtual std::uint64_t now_s() const {
        return now_ms() / 1000;
    }
};

/**
 * @brief System clock implementation (uses std::chrono)
 * 
 * Returns actual monotonic system time.
 */
class SystemClock final : public Clock {
public:
    std::uint64_t now_ms() const override;
};

/**
 * @brief Test clock implementation
 * 
 * Allows deterministic testing by setting time explicitly.
 */
class TestClock final : public Clock {
public:
    explicit TestClock(std::uint64_t initial_ms = 0) 
        : current_time_ms_(initial_ms) {}
    
    std::uint64_t now_ms() const override {
        return current_time_ms_;
    }
    
    /**
     * @brief Set current time
     * @param time_ms New time in milliseconds
     */
    void set_time(std::uint64_t time_ms) {
        current_time_ms_ = time_ms;
    }
    
    /**
     * @brief Advance time
     * @param delta_ms Milliseconds to advance
     */
    void advance(std::uint64_t delta_ms) {
        current_time_ms_ += delta_ms;
    }
    
private:
    std::uint64_t current_time_ms_;
};

/**
 * @brief Create a system clock instance
 */
std::shared_ptr<Clock> make_system_clock();

/**
 * @brief Create a test clock instance
 */
std::shared_ptr<Clock> make_test_clock(std::uint64_t initial_ms = 0);

} // namespace cfr_validator

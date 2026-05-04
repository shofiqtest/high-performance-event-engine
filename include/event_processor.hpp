#pragma once
#include "event.hpp"
#include "mpmc_queue.hpp"
#include "metrics.hpp"

#include <atomic>
#include <thread>
#include <functional>

namespace hpee {

// Consumes events from the shared queue on a dedicated thread.
// Calls a user-supplied handler for each event.
template<size_t QueueCapacity>
class EventProcessor {
public:
    using Queue   = MPMCQueue<Event, QueueCapacity>;
    using Handler = std::function<void(const Event&)>;

    EventProcessor(uint32_t id, Queue& queue, Metrics& metrics,
                   std::atomic<bool>& stop_flag, Handler handler)
        : id_(id)
        , queue_(queue)
        , metrics_(metrics)
        , stop_(stop_flag)
        , handler_(std::move(handler))
    {}

    void start() {
        thread_ = std::thread(&EventProcessor::run, this);
    }

    void join() {
        if (thread_.joinable()) thread_.join();
    }

private:
    void run() {
        Event e;
        uint32_t spin = 0;

        while (!stop_.load(std::memory_order_relaxed) ||
               queue_.size_approx() > 0)
        {
            if (queue_.pop(e)) {
                auto now     = Clock::now();
                auto latency = std::chrono::duration_cast<std::chrono::nanoseconds>(
                    now - e.timestamp);

                handler_(e);

                metrics_.record_latency(latency);
                metrics_.events_consumed.fetch_add(1, std::memory_order_relaxed);
                spin = 0;
            } else {
                // Exponential backoff: yield after 64 spins
                if (++spin > 64) {
                    std::this_thread::yield();
                    spin = 0;
                }
            }
        }
    }

    uint32_t           id_;
    Queue&             queue_;
    Metrics&           metrics_;
    std::atomic<bool>& stop_;
    Handler            handler_;
    std::thread        thread_;
};

} // namespace hpee

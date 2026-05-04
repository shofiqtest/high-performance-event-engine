#pragma once
#include "event.hpp"
#include "mpmc_queue.hpp"
#include "metrics.hpp"

#include <atomic>
#include <random>
#include <thread>
#include <cstdint>

namespace hpee {

// Simulates a physical sensor producing events at high rate.
// Each simulator runs on its own thread.
template<size_t QueueCapacity>
class SensorSimulator {
public:
    using Queue = MPMCQueue<Event, QueueCapacity>;

    SensorSimulator(uint32_t id, Queue& queue, Metrics& metrics,
                    uint64_t events_to_produce)
        : id_(id)
        , queue_(queue)
        , metrics_(metrics)
        , events_to_produce_(events_to_produce)
        , seq_(0)
    {}

    void start() {
        thread_ = std::thread(&SensorSimulator::run, this);
    }

    void join() {
        if (thread_.joinable()) thread_.join();
    }

private:
    void run() {
        std::mt19937 rng(id_ * 1234567891ULL);
        std::uniform_int_distribution<int>   type_dist(0, 3);
        std::uniform_real_distribution<float> val_dist(0.0f, 100.0f);
        std::uniform_int_distribution<int>    bpm_dist(40, 200);

        for (uint64_t i = 0; i < events_to_produce_; ++i) {
            Event e;
            e.sequence_id = seq_++;
            e.timestamp   = Clock::now();

            // Round-robin through event types
            switch (type_dist(rng)) {
                case 0: e.payload = TemperatureEvent{id_, val_dist(rng)};       break;
                case 1: e.payload = PressureEvent{id_, val_dist(rng) + 100.0f}; break;
                case 2: e.payload = HeartRateEvent{id_, (uint16_t)bpm_dist(rng)}; break;
                case 3: e.payload = VibrationEvent{id_, val_dist(rng)};         break;
            }

            // Spin until we push (or count as dropped)
            uint32_t retries = 0;
            while (!queue_.push(e)) {
                ++retries;
                if (retries > 1000) {
                    metrics_.events_dropped.fetch_add(1, std::memory_order_relaxed);
                    goto next;
                }
                std::this_thread::yield();
            }
            metrics_.events_produced.fetch_add(1, std::memory_order_relaxed);
            next:;
        }
    }

    uint32_t   id_;
    Queue&     queue_;
    Metrics&   metrics_;
    uint64_t   events_to_produce_;
    uint64_t   seq_;
    std::thread thread_;
};

} // namespace hpee

#include "event.hpp"
#include "mpmc_queue.hpp"
#include "metrics.hpp"
#include "sensor_simulator.hpp"
#include "event_processor.hpp"

#include <atomic>
#include <vector>
#include <cstdio>
#include <thread>
#include <chrono>
#include <memory>

// ── Configuration ───────────────────────────────────────────────
static constexpr size_t   QUEUE_CAPACITY    = 1 << 16; // 65536 slots
static constexpr uint32_t NUM_PRODUCERS     = 4;        // sensor threads
static constexpr uint32_t NUM_CONSUMERS     = 4;        // processor threads
static constexpr uint64_t EVENTS_PER_SENSOR = 500'000;  // per producer
// ────────────────────────────────────────────────────────────────

using namespace hpee;
using Queue = MPMCQueue<Event, QUEUE_CAPACITY>;

// Default event handler — lightweight processing to benchmark the engine
// not artificial work. In production this would route events to handlers.
static void process_event(const Event& e) {
    std::visit([](auto&& payload) {
        using T = std::decay_t<decltype(payload)>;
        // Minimal work — validate ranges (simulates real processing)
        if constexpr (std::is_same_v<T, TemperatureEvent>) {
            volatile bool ok = (payload.value > -273.15f); (void)ok;
        } else if constexpr (std::is_same_v<T, PressureEvent>) {
            volatile bool ok = (payload.value > 0.0f); (void)ok;
        } else if constexpr (std::is_same_v<T, HeartRateEvent>) {
            volatile bool ok = (payload.bpm > 0); (void)ok;
        } else if constexpr (std::is_same_v<T, VibrationEvent>) {
            volatile bool ok = (payload.magnitude >= 0.0f); (void)ok;
        }
    }, e.payload);
}

void print_config() {
    printf("╔══════════════════════════════════════════╗\n");
    printf("║  High-Performance Event Processing Engine ║\n");
    printf("╚══════════════════════════════════════════╝\n\n");
    printf("Configuration:\n");
    printf("  Queue capacity   : %zu slots\n",   QUEUE_CAPACITY);
    printf("  Producer threads : %u\n",          NUM_PRODUCERS);
    printf("  Consumer threads : %u\n",          NUM_CONSUMERS);
    printf("  Events/producer  : %llu\n",         (unsigned long long)EVENTS_PER_SENSOR);
    printf("  Total events     : %llu\n\n",
           (unsigned long long)((uint64_t)NUM_PRODUCERS * EVENTS_PER_SENSOR));
}

int main() {
    print_config();

    Queue              queue;
    Metrics            metrics;
    std::atomic<bool>  stop_flag{false};

    // Build processors
    std::vector<std::unique_ptr<EventProcessor<QUEUE_CAPACITY>>> processors;
    processors.reserve(NUM_CONSUMERS);
    for (uint32_t i = 0; i < NUM_CONSUMERS; ++i) {
        processors.push_back(std::make_unique<EventProcessor<QUEUE_CAPACITY>>(
            i, queue, metrics, stop_flag, process_event));
    }

    // Build producers
    std::vector<std::unique_ptr<SensorSimulator<QUEUE_CAPACITY>>> sensors;
    sensors.reserve(NUM_PRODUCERS);
    for (uint32_t i = 0; i < NUM_PRODUCERS; ++i) {
        sensors.push_back(std::make_unique<SensorSimulator<QUEUE_CAPACITY>>(
            i, queue, metrics, EVENTS_PER_SENSOR));
    }

    // ── Start benchmark ──────────────────────────────────────────
    auto t_start = Clock::now();

    for (auto& p : processors) p->start();
    for (auto& s : sensors)    s->start();

    // Wait for all producers to finish
    for (auto& s : sensors) s->join();

    // Signal processors to drain and exit
    stop_flag.store(true, std::memory_order_release);
    for (auto& p : processors) p->join();

    auto t_end = Clock::now();
    // ─────────────────────────────────────────────────────────────

    double elapsed = std::chrono::duration<double>(t_end - t_start).count();
    metrics.print(elapsed);

    return 0;
}

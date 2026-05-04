#pragma once
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>

namespace hpee {

// All counters are cache-line padded to prevent false sharing across threads.
struct alignas(64) Metrics {
    std::atomic<uint64_t> events_produced{0};
    std::atomic<uint64_t> events_consumed{0};
    std::atomic<uint64_t> events_dropped{0};   // queue was full
    std::atomic<uint64_t> total_latency_ns{0}; // sum of processing latencies

    void record_latency(std::chrono::nanoseconds ns) noexcept {
        total_latency_ns.fetch_add(
            static_cast<uint64_t>(ns.count()),
            std::memory_order_relaxed);
    }

    void print(double elapsed_sec) const {
        uint64_t produced  = events_produced.load();
        uint64_t consumed  = events_consumed.load();
        uint64_t dropped   = events_dropped.load();
        uint64_t latency   = total_latency_ns.load();

        double throughput  = consumed / elapsed_sec;
        double avg_lat_us  = consumed > 0
            ? static_cast<double>(latency) / consumed / 1000.0
            : 0.0;
        double drop_pct    = produced > 0
            ? 100.0 * dropped / produced
            : 0.0;

        printf("\n========== BENCHMARK RESULTS ==========\n");
        printf("  Duration        : %.2f s\n",    elapsed_sec);
        printf("  Events produced : %llu\n",        (unsigned long long)produced);
        printf("  Events consumed : %llu\n",        (unsigned long long)consumed);
        printf("  Events dropped  : %llu (%.2f%%)\n", (unsigned long long)dropped, drop_pct);
        printf("  Throughput      : %.0f events/sec\n", throughput);
        printf("  Avg latency     : %.2f us\n",    avg_lat_us);
        printf("=======================================\n\n");
    }
};

} // namespace hpee

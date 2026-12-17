# High-Performance Event Processing Engine (C++)

A production-grade, lock-free multi-threaded event processing engine built with modern C++17. Handles millions of events per second from simulated IoT/medical sensors.

## Architecture

```
[Sensor 0] ──┐
[Sensor 1] ──┤──► [ Lock-Free MPMC Queue ] ──► [Processor 0]
[Sensor 2] ──┤       (65536 slots)          ──► [Processor 1]
[Sensor 3] ──┘                              ──► [Processor 2]
                                            ──► [Processor 3]
                                                     │
                                              [ Metrics Collector ]
                                         (throughput, latency, drops)
```

## Key Features

- **Lock-Free MPMC Queue** — Dmitry Vyukov's bounded queue using atomic CAS operations. No mutex, no contention.
- **Cache-Line Alignment** — All shared data structures aligned to 64 bytes to eliminate false sharing.
- **Exponential Backoff** — Consumers yield after spin threshold to avoid wasting CPU.
- **Zero-Copy Events** — Move semantics throughout, no heap allocation in the hot path.
- **std::variant Dispatch** — Type-safe, zero-overhead event type handling.
- **Real-Time Metrics** — Throughput, average latency, and drop rate reported per run.

## Performance

Measured on an 8-core AMD Ryzen 7 250 laptop (Fedora 42 on WSL2, GCC 15.2, `-O3 -march=native`), range over 5 runs:

| Config | Events | Throughput | Avg Latency |
|--------|--------|------------|-------------|
| 4P / 4C | 2,000,000 | 4.0–5.3M events/sec | 1.0–3.0 ms |
| 8P / 8C | 8,000,000 | 4.8–5.7M events/sec | 4.0–6.1 ms |

Latency is measured from event creation to consumption while producers run at full speed, so it includes time spent waiting in the queue. The default build runs 4P / 4C; for 8P / 8C, change `NUM_PRODUCERS`, `NUM_CONSUMERS` and `EVENTS_PER_SENSOR` in `src/main.cpp`. Results depend on the machine.

## Build

### Prerequisites
- CMake 3.16+
- GCC 9+ or Clang 10+ (C++17)
- On Windows: MinGW-w64 or MSVC 2019+

### Linux / macOS
```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
./event_engine
```

### Windows (MinGW)
```bash
mkdir build && cd build
cmake .. -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
mingw32-make
./event_engine.exe
```

### Windows (MSVC)
```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . --config Release
.\Release\event_engine.exe
```

## Project Structure

```
.
├── include/
│   ├── event.hpp            # Event types (std::variant)
│   ├── mpmc_queue.hpp       # Lock-free MPMC ring buffer
│   ├── sensor_simulator.hpp # Multi-threaded sensor producers
│   ├── event_processor.hpp  # Multi-threaded event consumers
│   └── metrics.hpp          # Performance metrics collector
├── src/
│   └── main.cpp             # Benchmark runner
└── CMakeLists.txt
```

## Tech Stack

`C++17` `std::atomic` `std::variant` `std::thread` `Lock-Free Queue` `CMake` `CAS Operations` `Cache-Line Alignment`

## Author

Md Shofiqul Islam — Embedded Systems & Cloud Engineer

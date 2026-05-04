#pragma once
#include <cstdint>
#include <chrono>
#include <variant>
#include <string>

namespace hpee {

using Clock     = std::chrono::steady_clock;
using TimePoint = std::chrono::time_point<Clock>;

// Sensor event types
struct TemperatureEvent {
    uint32_t sensor_id;
    float    value;        // Celsius
};

struct PressureEvent {
    uint32_t sensor_id;
    float    value;        // kPa
};

struct HeartRateEvent {
    uint32_t patient_id;
    uint16_t bpm;
};

struct VibrationEvent {
    uint32_t sensor_id;
    float    magnitude;
};

// Tagged union — zero-cost abstraction with std::variant
using EventPayload = std::variant<
    TemperatureEvent,
    PressureEvent,
    HeartRateEvent,
    VibrationEvent
>;

struct Event {
    uint64_t     sequence_id;
    TimePoint    timestamp;
    EventPayload payload;
};

// Event type names for reporting
inline const char* event_type_name(const Event& e) {
    return std::visit([](auto&& p) -> const char* {
        using T = std::decay_t<decltype(p)>;
        if constexpr (std::is_same_v<T, TemperatureEvent>) return "Temperature";
        if constexpr (std::is_same_v<T, PressureEvent>)    return "Pressure";
        if constexpr (std::is_same_v<T, HeartRateEvent>)   return "HeartRate";
        if constexpr (std::is_same_v<T, VibrationEvent>)   return "Vibration";
        return "Unknown";
    }, e.payload);
}

} // namespace hpee

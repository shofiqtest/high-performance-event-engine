#pragma once
#include <atomic>
#include <cassert>
#include <cstddef>
#include <new>

namespace hpee {

// Dmitry Vyukov's lock-free bounded MPMC queue.
// Cache-line aligned to prevent false sharing.
// Capacity must be a power of 2.
template<typename T, size_t Capacity>
class MPMCQueue {
    static_assert((Capacity & (Capacity - 1)) == 0,
                  "Capacity must be a power of 2");
    static_assert(Capacity >= 2, "Capacity must be >= 2");

    struct alignas(64) Cell {
        std::atomic<size_t> sequence;
        T                   data;
    };

    static constexpr size_t MASK = Capacity - 1;

    alignas(64) Cell                 buffer_[Capacity];
    alignas(64) std::atomic<size_t>  enqueue_pos_{0};
    alignas(64) std::atomic<size_t>  dequeue_pos_{0};

public:
    MPMCQueue() noexcept {
        for (size_t i = 0; i < Capacity; ++i)
            buffer_[i].sequence.store(i, std::memory_order_relaxed);
    }

    // Non-copyable, non-movable
    MPMCQueue(const MPMCQueue&)            = delete;
    MPMCQueue& operator=(const MPMCQueue&) = delete;

    // Returns false if queue is full (non-blocking)
    bool push(T const& data) noexcept {
        size_t pos = enqueue_pos_.load(std::memory_order_relaxed);
        for (;;) {
            Cell*  cell = &buffer_[pos & MASK];
            size_t seq  = cell->sequence.load(std::memory_order_acquire);
            auto   diff = static_cast<intptr_t>(seq) - static_cast<intptr_t>(pos);

            if (diff == 0) {
                if (enqueue_pos_.compare_exchange_weak(
                        pos, pos + 1, std::memory_order_relaxed)) {
                    cell->data = data;
                    cell->sequence.store(pos + 1, std::memory_order_release);
                    return true;
                }
            } else if (diff < 0) {
                return false; // full
            } else {
                pos = enqueue_pos_.load(std::memory_order_relaxed);
            }
        }
    }

    bool push(T&& data) noexcept {
        size_t pos = enqueue_pos_.load(std::memory_order_relaxed);
        for (;;) {
            Cell*  cell = &buffer_[pos & MASK];
            size_t seq  = cell->sequence.load(std::memory_order_acquire);
            auto   diff = static_cast<intptr_t>(seq) - static_cast<intptr_t>(pos);

            if (diff == 0) {
                if (enqueue_pos_.compare_exchange_weak(
                        pos, pos + 1, std::memory_order_relaxed)) {
                    cell->data = std::move(data);
                    cell->sequence.store(pos + 1, std::memory_order_release);
                    return true;
                }
            } else if (diff < 0) {
                return false;
            } else {
                pos = enqueue_pos_.load(std::memory_order_relaxed);
            }
        }
    }

    // Returns false if queue is empty (non-blocking)
    bool pop(T& data) noexcept {
        size_t pos = dequeue_pos_.load(std::memory_order_relaxed);
        for (;;) {
            Cell*  cell = &buffer_[pos & MASK];
            size_t seq  = cell->sequence.load(std::memory_order_acquire);
            auto   diff = static_cast<intptr_t>(seq) - static_cast<intptr_t>(pos + 1);

            if (diff == 0) {
                if (dequeue_pos_.compare_exchange_weak(
                        pos, pos + 1, std::memory_order_relaxed)) {
                    data = std::move(cell->data);
                    cell->sequence.store(pos + Capacity, std::memory_order_release);
                    return true;
                }
            } else if (diff < 0) {
                return false; // empty
            } else {
                pos = dequeue_pos_.load(std::memory_order_relaxed);
            }
        }
    }

    size_t size_approx() const noexcept {
        size_t enq = enqueue_pos_.load(std::memory_order_relaxed);
        size_t deq = dequeue_pos_.load(std::memory_order_relaxed);
        return (enq > deq) ? (enq - deq) : 0;
    }
};

} // namespace hpee

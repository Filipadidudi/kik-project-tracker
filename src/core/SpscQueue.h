#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <type_traits>

namespace ks
{

/** Fixed-size wait-free queue between exactly ONE producer thread and ONE
    consumer thread. Never allocates, never blocks: when full, push() drops the
    item and returns false.
*/
template <typename T, std::size_t Capacity>
class SpscQueue
{
    static_assert (std::is_trivially_copyable_v<T>);
    static_assert (Capacity > 1 && (Capacity & (Capacity - 1)) == 0, "Capacity must be a power of two");
    static_assert (std::atomic<std::size_t>::is_always_lock_free);

public:
    bool push (const T& item) noexcept
    {
        const auto write = writePos.load (std::memory_order_relaxed);

        if (write - readPos.load (std::memory_order_acquire) == Capacity)
            return false;

        slots[write & (Capacity - 1)] = item;
        writePos.store (write + 1, std::memory_order_release);
        return true;
    }

    bool pop (T& item) noexcept
    {
        const auto read = readPos.load (std::memory_order_relaxed);

        if (read == writePos.load (std::memory_order_acquire))
            return false;

        item = slots[read & (Capacity - 1)];
        readPos.store (read + 1, std::memory_order_release);
        return true;
    }

private:
    std::array<T, Capacity> slots {};
    alignas (64) std::atomic<std::size_t> writePos { 0 };
    alignas (64) std::atomic<std::size_t> readPos { 0 };
};

} // namespace ks

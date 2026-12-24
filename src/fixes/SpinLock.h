#pragma once
// Game-free BSSpinLock acquire and the VM lock profiler buckets, shared by src/fixes/VmLocks.cpp and the host tests.
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <intrin.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <format>
#include <span>
#include <string>
#include <vector>

namespace fusionpapyrus::fixes::spinlock
{
    // BSSpinLock: the owner's thread id, then the recursion count (0 = free).
    struct Word
    {
        std::uint32_t owningThread;
        std::uint32_t lockCount;
    };
    static_assert(sizeof(Word) == 8);

    struct Waits
    {
        std::uint32_t pauses = 0;
        std::uint32_t sleeps = 0;
        bool contended = false;  // the first attempt did not take the lock
    };

    inline constexpr std::uint32_t kSleepZeroTries = 10000;
    inline constexpr std::uint32_t kPauseTries = 100;
    // The full first BSSpinLock::Lock instructions on OG 1.10.163 and AE 1.11.240:
    // mov [rsp+18h], rsi; push rdi; sub rsp, 20h; mov rdi, rcx.
    inline constexpr auto kLockPrologue = std::to_array<std::uint8_t>({
        0x48, 0x89, 0x74, 0x24, 0x18, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0xF9 });

    namespace detail
    {
        inline bool TryTake(Word& a_lock) noexcept
        {
            std::uint32_t expected = 0;
            return std::atomic_ref(a_lock.lockCount).compare_exchange_strong(expected, 1);
        }

        // Vanilla's wait after a failed CAS: Sleep(0) for the first 10000 retries, Sleep(1) after.
        inline void SleepUntilTaken(Word& a_lock, Waits& a_waits) noexcept
        {
            std::uint32_t tries = 0;
            do {
                DWORD ms = 1;
                if (tries < kSleepZeroTries) {
                    ++tries;
                    ms = 0;
                }
                ::Sleep(ms);
                ++a_waits.sleeps;
            } while (!TryTake(a_lock));
        }

        inline void Own(Word& a_lock, std::uint32_t a_self) noexcept
        {
            std::atomic_ref(a_lock.owningThread).store(a_self, std::memory_order_relaxed);
            _mm_mfence();
        }
    }

    // BSSpinLock::Lock. Vanilla: CAS, then the Sleep loop. PauseFirst: up to 100 test-before-CAS rounds with
    // _mm_pause, then vanilla's Sleep loop unchanged.
    template <bool PauseFirst>
    Waits Lock(Word& a_lock, std::uint32_t a_self) noexcept
    {
        Waits waits;
        if (std::atomic_ref(a_lock.owningThread).load(std::memory_order_relaxed) == a_self) {
            std::atomic_ref(a_lock.lockCount).fetch_add(1);
            return waits;
        }
        if constexpr (PauseFirst) {
            for (; waits.pauses < kPauseTries; ++waits.pauses) {
                if (std::atomic_ref(a_lock.lockCount).load(std::memory_order_relaxed) == 0 && detail::TryTake(a_lock)) {
                    waits.contended = waits.pauses != 0;
                    detail::Own(a_lock, a_self);
                    return waits;
                }
                _mm_pause();
            }
        } else if (detail::TryTake(a_lock)) {
            detail::Own(a_lock, a_self);
            return waits;
        }
        waits.contended = true;
        detail::SleepUntilTaken(a_lock, waits);
        detail::Own(a_lock, a_self);
        return waits;
    }

    // The engine's BSSpinLock::Unlock (inlined everywhere; never hooked), for the host benchmark.
    inline void Unlock(Word& a_lock) noexcept
    {
        std::atomic_ref count(a_lock.lockCount);
        std::uint32_t expected = 1;
        if (count.load() == expected) {
            std::atomic_ref(a_lock.owningThread).store(0, std::memory_order_relaxed);
            count.compare_exchange_strong(expected, 0);
        } else {
            --count;
        }
    }

    // ---- Profiler ----
    // Internal::VirtualMachine spans [vm, vm + 0xC080); BSSpinLock is 4-aligned, so one bucket per 4 bytes.
    inline constexpr std::uintptr_t kVmSize = 0xC080;
    inline constexpr std::size_t kVmBuckets = kVmSize / 4;
    inline constexpr std::size_t kOtherBucket = kVmBuckets;  // every lock outside the VM object
    inline constexpr std::size_t kBucketCount = kVmBuckets + 1;

    inline std::size_t Bucket(std::uintptr_t a_lock, std::uintptr_t a_vm) noexcept
    {
        return a_vm && a_lock >= a_vm && a_lock - a_vm < kVmSize ? (a_lock - a_vm) / 4 : kOtherBucket;
    }

    // VM lock offsets, the same on OG and AE.
    inline const char* VmLockName(std::uintptr_t a_offset) noexcept
    {
        switch (a_offset) {
        case 0xC0: return "TypeInfo";
        case 0x240: return "FuncQueue";
        case 0xBD30: return "SuspendQueue";
        case 0xBD58: return "RunningStacks";
        case 0xBDC4: return "FrozenStacks";
        case 0xBDF8: return "AttachedScripts";
        case 0xBFB0: return "EventRelay";
        default: return nullptr;
        }
    }

    struct Row
    {
        std::size_t bucket = 0;
        std::uint64_t acquires = 0, contended = 0, pauses = 0, sleeps = 0, ticks = 0;
    };

    struct Stats
    {
        std::atomic<std::uint64_t> acquires{}, contended{}, pauses{}, sleeps{}, ticks{};

        void Add(const Waits& a_waits, std::uint64_t a_ticks) noexcept
        {
            acquires.fetch_add(1, std::memory_order_relaxed);
            if (a_waits.contended)
                contended.fetch_add(1, std::memory_order_relaxed);
            if (a_waits.pauses)
                pauses.fetch_add(a_waits.pauses, std::memory_order_relaxed);
            if (a_waits.sleeps)
                sleeps.fetch_add(a_waits.sleeps, std::memory_order_relaxed);
            ticks.fetch_add(a_ticks, std::memory_order_relaxed);
        }
    };

    // Drains every bucket that saw an acquire, the most time inside Lock first.
    inline std::vector<Row> TakeRows(std::span<Stats> a_buckets)
    {
        std::vector<Row> rows;
        for (std::size_t i = 0; i < a_buckets.size(); ++i) {
            auto& s = a_buckets[i];
            if (!s.acquires.load(std::memory_order_relaxed))
                continue;
            rows.push_back({ i, s.acquires.exchange(0), s.contended.exchange(0), s.pauses.exchange(0), s.sleeps.exchange(0),
                s.ticks.exchange(0) });
        }
        std::ranges::sort(rows, std::ranges::greater{}, &Row::ticks);
        return rows;
    }

    inline std::string RowLabel(std::size_t a_bucket)
    {
        if (a_bucket == kOtherBucket)
            return "non-VM (all)";
        const auto offset = a_bucket * 4;
        const auto* name = VmLockName(offset);
        return name ? std::format("{} +{:X}", name, offset) : std::format("VM +{:X}", offset);
    }

    inline std::string FormatTable(std::span<const Row> a_rows, double a_seconds, double a_ticksPerSecond)
    {
        std::string text = std::format("Papyrus VM locks over {:.1f} s (time inside BSSpinLock::Lock):\n"
                                       "{:<24} {:>10} {:>10} {:>11} {:>11} {:>8} {:>8}",
            a_seconds, "lock", "acq/s", "contended%", "pauses/s", "sleeps/s", "ms/s", "avg ns");
        for (const auto& row : a_rows) {
            const double seconds = row.ticks / a_ticksPerSecond;
            text += std::format("\n{:<24} {:>10.0f} {:>10.2f} {:>11.0f} {:>11.0f} {:>8.3f} {:>8.0f}", RowLabel(row.bucket),
                row.acquires / a_seconds, 100.0 * row.contended / row.acquires, row.pauses / a_seconds, row.sleeps / a_seconds,
                1000.0 * seconds / a_seconds, 1e9 * seconds / row.acquires);
        }
        return text;
    }
}

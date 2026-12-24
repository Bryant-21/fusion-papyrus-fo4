#pragma once

#include <array>
#include <atomic>
#include <cstdint>
#include <span>

namespace fusionpapyrus::fixes::stackdump
{
    inline constexpr std::uint32_t kMaxStacks = 32;

    class Limiter
    {
    public:
        bool TryBegin(std::uint64_t a_nowMs, std::uint64_t a_intervalMs) noexcept
        {
            auto next = next_.load(std::memory_order_relaxed);
            while (a_nowMs >= next) {
                if (next_.compare_exchange_weak(next, a_nowMs + a_intervalMs, std::memory_order_relaxed))
                    return true;
            }
            return false;
        }

    private:
        std::atomic<std::uint64_t> next_{ 0 };
    };

    inline bool TakeStack(std::uint32_t& a_remaining) noexcept
    {
        if (!a_remaining)
            return false;
        --a_remaining;
        return true;
    }

    inline constexpr auto kOverflowOg = std::to_array<std::uint8_t>({
        0x40, 0x57, 0x41, 0x56, 0x48, 0x83, 0xEC, 0x58 });
    inline constexpr auto kOverflowAe = std::to_array<std::uint8_t>({
        0x40, 0x55, 0x53, 0x56, 0x57, 0x41, 0x54, 0x41, 0x57, 0x48, 0x8B, 0xEC, 0x48, 0x83, 0xEC, 0x78 });
    inline constexpr auto kDumpOg = std::to_array<std::uint8_t>({
        0x40, 0x55, 0x53, 0x56, 0x57, 0x41, 0x54, 0x41, 0x56, 0x41, 0x57, 0x48, 0x8B, 0xEC, 0x48, 0x83, 0xEC, 0x70 });
    inline constexpr auto kDumpAe = std::to_array<std::uint8_t>({
        0x40, 0x55, 0x53, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56, 0x41, 0x57, 0x48, 0x8B, 0xEC, 0x48, 0x83, 0xEC, 0x68 });
    inline constexpr auto kStack = std::to_array<std::uint8_t>({
        0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x30 });
    inline constexpr auto kPending = std::to_array<std::uint8_t>({
        0x48, 0x8B, 0xC4, 0x55, 0x48, 0x8D, 0xA8, 0x58, 0xF8, 0xFF, 0xFF, 0x48, 0x81, 0xEC, 0xA0, 0x08, 0x00, 0x00 });

    inline std::array<std::span<const std::uint8_t>, 4> EntryBytes(bool a_og)
    {
        return { kStack, kPending,
            a_og ? std::span<const std::uint8_t>(kDumpOg) : kDumpAe,
            a_og ? std::span<const std::uint8_t>(kOverflowOg) : kOverflowAe };
    }

    void Install(bool a_enabled, std::uint32_t a_intervalSeconds);
}

#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <span>

namespace fusionpapyrus::fixes::bufferedreads
{
    inline constexpr std::uint64_t kMaxBufferedSize = 64 * 1024 * 1024;

    inline std::uint32_t ReadBuffer(std::span<const std::uint8_t> a_buffer,
        std::uint64_t& a_position, std::span<std::uint8_t> a_output)
    {
        if (a_output.empty())
            return 0;
        std::memset(a_output.data(), 0, a_output.size());
        if (a_position >= a_buffer.size())
            return 1;
        const auto count = std::min<std::uint64_t>(a_output.size(), a_buffer.size() - a_position);
        std::memcpy(a_output.data(), a_buffer.data() + a_position, static_cast<std::size_t>(count));
        a_position += count;
        return count == a_output.size() ? 0 : 1;
    }

    inline constexpr auto kRead = std::to_array<std::uint8_t>({
        0x48, 0x89, 0x5C, 0x24, 0x18, 0x48, 0x89, 0x6C, 0x24, 0x20, 0x57, 0x48, 0x83, 0xEC, 0x20 });
    inline constexpr auto kSeek = std::to_array<std::uint8_t>({
        0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x6C, 0x24, 0x18, 0x48, 0x89, 0x74, 0x24, 0x20, 0x57, 0x48, 0x83, 0xEC, 0x20 });
    inline constexpr auto kClose = std::to_array<std::uint8_t>({
        0x40, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x80, 0x79, 0x38, 0x00 });
    inline constexpr auto kDestroyOg = std::to_array<std::uint8_t>({
        0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x8B, 0xDA, 0x48, 0x8B, 0xF9 });
    inline constexpr auto kOpenOg = std::to_array<std::uint8_t>({
        0x4C, 0x8B, 0xDC, 0x56, 0x57, 0x48, 0x81, 0xEC, 0x48, 0x01, 0x00, 0x00, 0x80, 0x79, 0x38, 0x00 });
    inline constexpr auto kOpenAe = std::to_array<std::uint8_t>({
        0x4C, 0x8B, 0xDC, 0x55, 0x41, 0x56, 0x48, 0x81, 0xEC, 0x58, 0x01, 0x00, 0x00, 0x80, 0x79, 0x38, 0x00 });

    inline std::array<std::span<const std::uint8_t>, 5> EntryBytes(bool a_og)
    {
        return { kRead, kSeek, kClose,
            a_og ? std::span<const std::uint8_t>(kDestroyOg) : kClose,
            a_og ? std::span<const std::uint8_t>(kOpenOg) : kOpenAe };
    }

    void Install(bool a_enabled);
}

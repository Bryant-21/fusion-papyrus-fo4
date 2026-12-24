#pragma once

// Game-free helpers behind the Fusion:FO76 natives, so tests/ can check them on the host.
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <algorithm>
#include <random>
#include <string>
#include <string_view>
#include <vector>

namespace fusionpapyrus::fo76::pure {

// Utility.IntToHex: 8 upper-case hex digits, as FormIDs are printed.
inline std::string IntToHex(std::int32_t value)
{
    char buffer[9]{};
    std::snprintf(buffer, sizeof(buffer), "%08X", static_cast<std::uint32_t>(value));
    return buffer;
}

// Utility.SplitStringChars: one Int per byte (Papyrus strings are narrow).
inline std::vector<std::int32_t> SplitStringChars(std::string_view text)
{
    std::vector<std::int32_t> out;
    out.reserve(text.size());
    for (const unsigned char c : text) out.push_back(c);
    return out;
}

// Utility.Now*: local wall-clock time. Day of week 0 = Sunday, day of year 1-based, month 1-based.
struct Clock
{
    std::int32_t year, month, day, dayOfWeek, dayOfYear, hour, minute, second;
};

inline Clock LocalClock(std::time_t now)
{
    std::tm tm{};
    localtime_s(&tm, &now);
    return { tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, tm.tm_wday, tm.tm_yday + 1, tm.tm_hour, tm.tm_min, tm.tm_sec };
}

// Papyrus arrays are capped at 128 elements.
inline constexpr std::int32_t kMaxArray = 128;

// Utility.RandomIntsFromSeed / RandomFloatsFromSeed: the same seed always gives the same sequence.
// Not FO76's generator (unknown), so sequences differ from FO76's; bounds are inclusive like Utility.RandomInt.
inline std::vector<std::int32_t> RandomIntsFromSeed(std::int32_t seed, std::int32_t count, std::int32_t lo, std::int32_t hi)
{
    if (lo > hi) std::swap(lo, hi);
    std::mt19937 rng(static_cast<std::uint32_t>(seed));
    std::vector<std::int32_t> out;
    for (std::int32_t i = 0; i < std::clamp(count, 0, kMaxArray); ++i) {
        out.push_back(lo + static_cast<std::int32_t>(rng() % (static_cast<std::uint64_t>(hi) - lo + 1)));
    }
    return out;
}

inline std::vector<float> RandomFloatsFromSeed(std::int32_t seed, std::int32_t count, float lo, float hi)
{
    std::mt19937 rng(static_cast<std::uint32_t>(seed));
    std::vector<float> out;
    for (std::int32_t i = 0; i < std::clamp(count, 0, kMaxArray); ++i) {
        out.push_back(lo + (hi - lo) * static_cast<float>(rng() / 4294967296.0));
    }
    return out;
}
}

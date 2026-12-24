#pragma once

// Game-free part of Get/SetActivatorRadioStation (src/JIPRadio.cpp): which talking activator (station) a receiver
// frequency belongs to. The porting tool gives each station TACT its channel in RADR, in tenths of a MHz.

#include <cmath>
#include <cstdint>
#include <span>

namespace fusionpapyrus::jip::radio::pure {
struct Station {
    std::uint32_t formID{};
    float frequency{};
};

// Converted channels are a tenth apart, so a station matches within half of that.
inline constexpr float kChannelTolerance = 0.05f;

// The station on a_frequency (the nearest within kChannelTolerance), 0 when none.
inline std::uint32_t StationOn(float a_frequency, std::span<const Station> a_stations)
{
    std::uint32_t best = 0;
    float bestDistance = kChannelTolerance;
    for (const auto& station : a_stations) {
        const float distance = std::fabs(station.frequency - a_frequency);
        if (station.formID && distance <= bestDistance) {
            best = station.formID;
            bestDistance = distance;
        }
    }
    return best;
}
}

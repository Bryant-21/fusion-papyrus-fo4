#pragma once

// Game-free part of Fusion:JIP.ToggleNoGunWobble (src/JIPGunWobble.cpp).

#include <cstdint>
#include <unordered_set>

namespace fusionpapyrus::jip::gunwobble::pure {
// 1 adds the actor, 0 removes it, negative only reads; returns whether it was in the set before.
inline bool Toggle(std::unordered_set<std::uint32_t>& a_set, std::uint32_t a_formID, std::int32_t a_enable)
{
    const bool was = a_set.contains(a_formID);
    if (a_enable > 0)
        a_set.insert(a_formID);
    else if (a_enable == 0)
        a_set.erase(a_formID);
    return was;
}
}

#pragma once

// Host-testable parts of Fusion:Geck's later natives (src/GeckFnvx.cpp).
#include <algorithm>
#include <cctype>
#include <string_view>

namespace fusionpapyrus::geck::fnvx::pure {

// One active effect, as GetRadiationLevel reads it.
struct RadEffect
{
    bool valueModifier;  // ValueModifier or PeakValueModifier archetype
    bool onRads;         // primary actor value is Rads
    bool detrimental;    // adds rads (RadAway and rad-restoring food are not detrimental)
    bool inactive;
    bool lasting;        // has a duration, NoDuration or a constant effect: exposure, not a one-off dose
    float magnitude;     // per second for a lasting value modifier
};

// Fallout4.esm radiation sources (rad zones, water, storms) are lasting detrimental value modifiers on Rads.
inline bool IsRadExposure(const RadEffect& a_effect)
{
    return a_effect.valueModifier && a_effect.onRads && a_effect.detrimental && !a_effect.inactive && a_effect.lasting &&
           a_effect.magnitude > 0.0F;
}

// FNV misc stats (GetPCMiscStat) the porting tool has no Fallout 4 stat for. Each one Fallout 4's stat manager lacks is
// added to it, so Game.IncrementStat counts it, the save keeps it and the Pip-Boy lists it once it is not 0.
inline constexpr std::string_view kFnvMiscStats[] = {
    "Quests Completed", "Stimpaks Taken", "Rad-X Taken", "RadAway Taken", "Chems Taken", "Mines Disarmed", "Pockets Picked",
    "Books Read", "Weapons Created", "People Mezzed", "Captives Rescued", "Paralyzing Punches", "Contracts Completed",
    "Mysterious Stranger Visits", "Doctor Bags Used", "Challenges Completed", "Miss Fortunate Occurrences", "Disintegrations",
    "Have Limbs Crippled", "Speech Failures", "Items Crafted", "Weapon Modifications", "Items Repaired", "Total Things Killed",
    "Dismembered Limbs", "Caravan Games Won", "Caravan Games Lost", "Barter Amount Traded", "Roulette Games Played",
    "Blackjack Games Played", "Slots Games Played",
};

// GECK form type names are record signatures ("TERM", "NPC_"); the compiler takes them in any case.
inline bool SameFormType(std::string_view a_signature, std::string_view a_name)
{
    return a_signature.size() == a_name.size() &&
           std::equal(a_signature.begin(), a_signature.end(), a_name.begin(), [](char a, char b) {
               return std::toupper(static_cast<unsigned char>(a)) == std::toupper(static_cast<unsigned char>(b));
           });
}
}

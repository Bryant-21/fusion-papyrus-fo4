#pragma once

// Host-testable part of ShowOff NVSE's WeaponHasFlag (src/NVSEShowOff.cpp).
#include "JIPPure.h"

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace fusionpapyrus::nvse::showoff::pure {

// ShowOff's flag index: 0-7 FNV WEAP DNAM Flags1, 8+ Flags2 (index - 8). The Fallout 4 WEAP flag of the same
// meaning, if Fallout 4 has one.
inline std::optional<std::uint32_t> Fo4WeaponFlag(std::int32_t a_fnvFlag)
{
    switch (a_fnvFlag) {
    case 0: return 0x00004000;   // Ignores Normal Weapon Resistance
    case 1: return 0x00008000;   // Automatic
    case 2: return 0x00200000;   // Has Scope
    case 3: return 0x00020000;   // Can't Drop
    case 4: return 0x00040000;   // Hide Backpack
    case 5: return 0x00080000;   // Embedded Weapon
    case 7: return 0x00100000;   // Non-Playable
    case 8: return 0x00000001;   // Player Only
    case 9: return 0x00000002;   // NPCs Use Ammo
    case 10: return 0x00000004;  // No Jam After Reload
    case 12: return 0x00000010;  // Minor Crime
    case 13: return 0x00000020;  // Range - Fixed
    case 14: return 0x00000040;  // Not Used In Normal Combat
    default: return std::nullopt;
    }
}

// A flag word as scripts see it: word 1 = DNAM Flags1 (indices 0-7), word 2 = Flags2 (indices 8+). Bits Fallout 4 has a
// flag for follow that flag (a_fo4Flags); the others (Don't Use 1st Person IS Anim, the scope night-vision / from-mod
// bits, ...) are what GetWeaponFlags / SetWeaponFlag kept (a_kept: the stored value, else the catalog).
inline std::int32_t FnvWeaponFlags(int a_word, std::int32_t a_kept, std::uint32_t a_fo4Flags)
{
    const int first = a_word == 1 ? 0 : 8, count = a_word == 1 ? 8 : 24;
    auto out = static_cast<std::uint32_t>(a_kept);
    for (int bit = 0; bit < count; ++bit)
        if (const auto flag = Fo4WeaponFlag(first + bit)) out = (a_fo4Flags & *flag) ? out | (1u << bit) : out & ~(1u << bit);
    return static_cast<std::int32_t>(out);
}

// The Fallout 4 weapon flags after a_mask is written to flag word a_word: only the bits Fallout 4 has a flag for change.
inline std::uint32_t ApplyFnvWeaponFlags(int a_word, std::uint32_t a_mask, std::uint32_t a_fo4Flags)
{
    const int first = a_word == 1 ? 0 : 8, count = a_word == 1 ? 8 : 24;
    for (int bit = 0; bit < count; ++bit)
        if (const auto flag = Fo4WeaponFlag(first + bit)) a_fo4Flags = (a_mask >> bit) & 1u ? a_fo4Flags | *flag : a_fo4Flags & ~*flag;
    return a_fo4Flags;
}

// ShowOff's INI path: Data\config\<file>, ".ini" appended only when the path has no extension (unlike JIP, other
// extensions stay). Nothing for an absolute path or one with "..".
inline std::optional<std::string> IniPath(std::string_view a_file)
{
    auto p = jip::pure::SafeRelativePath(a_file);
    if (!p) return std::nullopt;
    if (p->find('.') == std::string::npos) *p += ".ini";
    return "Data\\config\\" + *p;
}

}

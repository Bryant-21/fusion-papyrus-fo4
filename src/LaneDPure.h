#pragma once

// Game-free helpers behind the FNV-gap natives of src/JIPLaneD.cpp, src/NVSELaneD.cpp and src/JohnnyGuitarLaneD.cpp,
// so tests/ can check them on the host. Behaviour follows the xNVSE / JIP LN / JohnnyGuitar commands; the code is ours.
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <string>
#include <string_view>

namespace fusionpapyrus::laned::pure {

// FNV weapon types as GetWeaponType returns them.
enum FnvWeaponType : std::int32_t {
    kHandToHandMelee, kOneHandMelee, kTwoHandMelee, kOneHandPistol, kOneHandPistolEnergy, kTwoHandRifle,
    kTwoHandAutomatic, kTwoHandRifleEnergy, kTwoHandHandle, kTwoHandLauncher, kOneHandGrenade, kOneHandMine,
    kOneHandLandMine, kOneHandThrown
};

struct GunTraits {
    bool pistol{}, automatic{}, energy{}, heavy{}, launcher{};
};

// FO4 WEAPON_TYPE (0 hand-to-hand .. 9 gun, 10 grenade, 11 mine) to FNV's: melee by hands, guns by their
// WeaponType* keywords and automatic flag, which is how Fallout 4 itself sorts them for animations and perks.
inline std::int32_t FnvWeaponTypeOf(std::int32_t a_fo4Type, const GunTraits& a_gun)
{
    switch (a_fo4Type) {
    case 0: return kHandToHandMelee;
    case 1: case 2: case 3: case 4: return kOneHandMelee;
    case 5: case 6: case 8: return kTwoHandMelee;
    case 7: return kTwoHandRifle;
    case 10: return kOneHandGrenade;
    case 11: return kOneHandMine;
    case 9:
        if (a_gun.launcher) return kTwoHandLauncher;
        if (a_gun.heavy) return kTwoHandHandle;
        if (a_gun.pistol) return a_gun.energy ? kOneHandPistolEnergy : kOneHandPistol;
        if (a_gun.energy) return kTwoHandRifleEnergy;
        return a_gun.automatic ? kTwoHandAutomatic : kTwoHandRifle;
    default: return kHandToHandMelee;
    }
}

// JohnnyGuitar's compass sector of a target: 0 ahead, then clockwise in 45-degree steps (1 front-right, 2 right ...
// 7 front-left). a_dx/a_dy from the player to the target; a_heading is the player's Z angle in radians (0 = +Y,
// clockwise), as both games store it.
inline std::int32_t CompassSector(float a_dx, float a_dy, float a_heading)
{
    constexpr double kTwoPi = 2.0 * std::numbers::pi;
    double relative = std::fmod(std::atan2(static_cast<double>(a_dx), static_cast<double>(a_dy)) - a_heading, kTwoPi);
    if (relative < 0.0) relative += kTwoPi;
    return static_cast<std::int32_t>(std::floor(relative / (kTwoPi / 8.0) + 0.5)) % 8;
}

// FO4 biped slots (bit n = slot 30 + n) that stand for an FNV equipment slot in SetEquippedCurrentHealth.
// shortcut: hand table of the FNV slots armor uses (head/hat/upper body/hands/eyewear/mask...); extend if a mod
// repairs others.
inline std::uint32_t BipedMaskForFnvSlot(std::int32_t a_fnvSlot)
{
    constexpr auto bit = [](int a_slot) { return 1u << (a_slot - 30); };
    switch (a_fnvSlot) {
    case 0: case 10: return bit(30) | bit(46);                                    // head, hat
    case 1: return bit(31);                                                        // hair
    case 2: return bit(33) | bit(36) | bit(41);                                    // upper body
    case 3: return bit(34);                                                        // left hand
    case 4: return bit(35);                                                        // right hand
    case 6: return bit(60);                                                        // Pip-Boy
    case 8: case 15: return bit(50);                                               // necklace, choker
    case 9: return bit(46);                                                        // headband
    case 11: return bit(47);                                                       // eyeglasses
    case 14: case 16: return bit(49);                                              // mask, mouth object
    default: return 0;
    }
}

// Lower-case file stem of a model path: "Meshes\\Creatures\\RoadRampager_TurretMG.NIF" -> "roadrampager_turretmg".
inline std::string ModelStem(std::string_view a_path)
{
    const auto slash = a_path.find_last_of("\\/");
    if (slash != std::string_view::npos) a_path.remove_prefix(slash + 1);
    if (const auto dot = a_path.find_last_of('.'); dot != std::string_view::npos) a_path = a_path.substr(0, dot);
    std::string out(a_path);
    std::ranges::transform(out, out.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return out;
}

// FNV absolute item health -> Fallout 4's health fraction (ExtraHealth), against the item's full health;
// items without one (Fallout 4 weapons) read the value as a percentage.
inline float HealthFraction(float a_health, float a_fullHealth)
{
    const float full = a_fullHealth > 0.0f ? a_fullHealth : 100.0f;
    return std::clamp(a_health / full, 0.0f, 1.0f);
}

}

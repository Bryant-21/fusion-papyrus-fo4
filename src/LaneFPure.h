#pragma once

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include <nlohmann/json.hpp>

#include "LaneDPure.h"

// Game-free helpers of the natives in src/*LaneF.cpp.
namespace fusionpapyrus::lanef::pure {

// ---- Item condition -------------------------------------------------------------------------------------------
// Fallout 4 keeps item condition as a fraction (ExtraHealth) where FNV keeps absolute health. Items without a full
// health of their own (Fallout 4 weapons have none) use 100, so FNV scripts read and write a percentage.
inline constexpr float kNoFullHealth = 100.0f;

inline float FullHealthOr100(float a_fullHealth) { return a_fullHealth > 0.0f ? a_fullHealth : kNoFullHealth; }
inline float AbsoluteHealth(float a_fraction, float a_fullHealth) { return std::clamp(a_fraction, 0.0f, 1.0f) * FullHealthOr100(a_fullHealth); }

// Same FNV equipment slot table as LaneDPure.h's.
using laned::pure::BipedMaskForFnvSlot;

inline constexpr std::int32_t kFnvWeaponSlot = 5;

// ---- Weapon critical damage ----------------------------------------------------------------------------------
// FNV adds a flat critDamage on a critical hit. Fallout 4 (HitData::DetermineCriticalDamage) adds
// (fCriticalDamageMult - 1) * the hit's damage. Same total for a hit of the weapon's own damage:
//   mult = 1 + critDamage / attackDamage   (attackDamage 0: mult 1, no bonus to scale).
inline float CritDamageMult(float a_flatBonus, float a_attackDamage)
{
    return a_attackDamage > 0.0f ? 1.0f + std::max(a_flatBonus, 0.0f) / a_attackDamage : 1.0f;
}

// ---- Weapon mod slots -------------------------------------------------------------------------------------------
// The porting tool gives each FNV mod slot 1-3 one attach parent slot on the WEAP,
// in slot order, and one OMOD on that attach point with the mod item as its loose mod. Bit N-1 = slot N's mod.
inline std::int32_t ModFlags(const std::vector<bool>& a_slotHasMod)
{
    std::int32_t flags = 0;
    for (std::size_t i = 0; i < a_slotHasMod.size() && i < 3; ++i)
        if (a_slotHasMod[i]) flags |= 1 << i;
    return flags;
}

inline bool SlotWanted(std::int32_t a_flags, std::size_t a_slotIndex) { return (a_flags >> a_slotIndex) & 1; }

// ---- Weapon skill -----------------------------------------------------------------------------------------------
// FNV skill actor values: 32 Barter .. 34 Energy Weapons, 38 Melee Weapons, 41 Guns, 45 Unarmed.
inline constexpr std::int32_t kFirstSkill = 32;
inline constexpr std::int32_t kSkillEnergyWeapons = 34;
inline constexpr std::int32_t kSkillExplosives = 35;
inline constexpr std::int32_t kSkillMeleeWeapons = 38;
inline constexpr std::int32_t kSkillGuns = 41;
inline constexpr std::int32_t kSkillUnarmed = 45;

// "XXXXXX:Plugin" -> FNV skill actor value, from LegacySkills/<plugin>.json (skill = legacy index - 32). Keys are lower-cased.
inline void ReadLegacySkills(std::string_view a_json, std::unordered_map<std::string, std::int32_t>& a_out)
{
    const auto doc = nlohmann::json::parse(a_json, nullptr, false);
    if (!doc.is_object() || !doc.contains("weapons") || !doc["weapons"].is_array()) return;
    for (const auto& w : doc["weapons"]) {
        if (!w.is_object() || !w.contains("weapon") || !w.contains("skill") || !w["weapon"].is_string() || !w["skill"].is_number_integer()) continue;
        auto key = w["weapon"].get<std::string>();
        std::ranges::transform(key, key.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        a_out[key] = kFirstSkill + w["skill"].get<std::int32_t>();
    }
}

inline std::string CatalogKey(std::uint32_t a_localID, std::string_view a_plugin)
{
    char id[16];
    std::snprintf(id, sizeof(id), "%06X:", a_localID);
    std::string key = id;
    key += a_plugin;
    std::ranges::transform(key, key.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return key;
}

// Weapons the porting tool has no row for (Fallout 4's own): FO4 weapon type 0 = hand to hand, 1-6 melee, else Guns,
// Energy Weapons for energy ammo/keywords.
inline std::int32_t FallbackSkill(std::uint32_t a_fo4WeaponType, bool a_energy)
{
    if (a_fo4WeaponType == 0) return kSkillUnarmed;
    if (a_fo4WeaponType <= 6) return kSkillMeleeWeapons;
    if (a_fo4WeaponType == 10 || a_fo4WeaponType == 11) return kSkillExplosives;
    return a_energy ? kSkillEnergyWeapons : kSkillGuns;
}

// ---- Reference walks (GetRefs / GetFirstRef) ---------------------------------------------------------------------
// xNVSE form type filter: 0 any, 200 any actor, 201 inventory item, otherwise the FNV kFormType code of the base.
inline constexpr std::int32_t kAnyType = 0;
inline constexpr std::int32_t kActorType = 200;
inline constexpr std::int32_t kInventoryItemType = 201;

// FNV codes of items a container can hold (armor, book, ingredient, misc, weapon, ammo, key, aid, note; 30 light
// only when carryable, decided by the caller).
inline bool IsInventoryType(std::int32_t a_fnvType)
{
    switch (a_fnvType) {
    case 24: case 25: case 29: case 31: case 40: case 41: case 46: case 47: case 49: return true;
    default: return false;
    }
}

inline bool TypeMatches(std::int32_t a_filter, std::int32_t a_fnvBaseType, bool a_isActor, bool a_carryableLight)
{
    switch (a_filter) {
    case kAnyType: return true;
    case kActorType: return a_isActor;
    case kInventoryItemType: return IsInventoryType(a_fnvBaseType) || (a_fnvBaseType == 30 && a_carryableLight);
    default: return a_fnvBaseType == a_filter;
    }
}

// Cell depth: 0 the cell itself, n the cells within n grid steps, < 0 every loaded cell.
inline bool WithinDepth(std::int32_t a_dx, std::int32_t a_dy, std::int32_t a_depth)
{
    return a_depth < 0 || (std::abs(a_dx) <= a_depth && std::abs(a_dy) <= a_depth);
}

// Angle (degrees, 0-180) between a heading (radians, Bethesda: 0 = +Y, clockwise) and the direction to (dx, dy).
inline float HeadingDelta(float a_heading, float a_dx, float a_dy)
{
    constexpr float kPi = 3.14159265358979f;
    float delta = std::atan2(a_dx, a_dy) - a_heading;
    while (delta > kPi) delta -= 2 * kPi;
    while (delta < -kPi) delta += 2 * kPi;
    return std::fabs(delta) * 180.0f / kPi;
}

// ---- Gamepad ----------------------------------------------------------------------------------------------------
// JIP IsButtonPressed: XInput wButtons bit mask (0x1000 A, 0x2000 B, 0x8000 Y, 0x200 RB, ...).
inline bool ButtonPressed(std::uint16_t a_buttons, std::int32_t a_mask) { return a_mask > 0 && (a_buttons & a_mask) != 0; }

}

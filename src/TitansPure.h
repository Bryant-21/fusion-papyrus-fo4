#pragma once

// Game-free parts of the FNV armor / weapon / actor / form commands New Vegas mods call (src/*Titans.cpp):
// converted-asset paths, the FNV -> Fallout 4 value mappings and the FNVFormData catalog.

#include <nlohmann/json.hpp>

#include <algorithm>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace fusionpapyrus::titans::pure {

// The references of every base form, from one walk over all forms. Creating or deleting any form changes the count.
// shortcut: a base form swapped by the game itself, or a form created and another deleted, shows after at most a second;
// drop the index from those events if a mod needs it sooner.
struct RefIndex
{
    using Clock = std::chrono::steady_clock;
    std::unordered_map<std::uint32_t, std::vector<std::uint32_t>> refsOf;
    std::size_t formCount = 0;
    Clock::time_point built{};

    bool Fresh(std::size_t a_formCount, Clock::time_point a_now) const
    {
        return formCount && formCount == a_formCount && a_now - built < std::chrono::seconds(1);
    }
};

inline char Lower(char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c; }

inline bool StartsWithI(std::string_view a_text, std::string_view a_prefix)
{
    if (a_text.size() < a_prefix.size()) return false;
    for (std::size_t i = 0; i < a_prefix.size(); ++i)
        if (Lower(a_text[i]) != Lower(a_prefix[i])) return false;
    return true;
}

// A model path as a script gives it ("meshes\a.nif", "Data/Meshes/a.nif" or "a.nif"), relative to Data\Meshes.
inline std::string MeshRelative(std::string_view a_path)
{
    std::string path(a_path);
    std::replace(path.begin(), path.end(), '/', '\\');
    std::string_view rest = path;
    while (!rest.empty() && (rest.front() == '\\' || rest.front() == ' ')) rest.remove_prefix(1);
    while (!rest.empty() && (rest.back() == ' ' || rest.back() == '\0')) rest.remove_suffix(1);
    if (StartsWithI(rest, "data\\")) rest.remove_prefix(5);
    if (StartsWithI(rest, "meshes\\")) rest.remove_prefix(7);
    return std::string(rest);
}

// Where to look for an FNV mesh path, in order: the porting tool puts FNV meshes under Meshes\fnv\,
// a mod that ships Fallout 4 meshes keeps its own path.
inline std::vector<std::string> MeshCandidates(std::string_view a_path)
{
    auto rest = MeshRelative(a_path);
    if (rest.empty()) return {};
    if (StartsWithI(rest, "fnv\\")) return { rest };
    return { "fnv\\" + rest, rest };
}

// The FNV spelling of a converted model path, which scripts compare against their own literals.
inline std::string FnvModelPath(std::string_view a_fo4Path)
{
    auto rest = MeshRelative(a_fo4Path);
    return StartsWithI(rest, "fnv\\") ? rest.substr(4) : rest;
}

// `<stem>_1stPerson.nif` beside a biped model: the first-person model cut from it.
inline std::string FirstPersonModelPath(std::string_view a_thirdPerson)
{
    const auto slash = a_thirdPerson.find_last_of("\\/");
    const auto at = slash == std::string_view::npos ? 0 : slash + 1;
    const auto file = a_thirdPerson.substr(at);
    const auto dot = file.rfind('.');
    return std::string(a_thirdPerson.substr(0, at)) + std::string(dot == std::string_view::npos ? file : file.substr(0, dot)) +
        "_1stPerson.nif";
}

// The armor addon that carries a converted FNV armor's own biped model: the one covering most of the armor's slots
// (hands and extras come before it); ties go to the
// later addon. -1 when there is none.
inline int PrimaryAddon(std::uint32_t a_armorSlots, std::span<const std::uint32_t> a_addonSlots)
{
    int best = -1, bestCount = -1;
    for (std::size_t i = 0; i < a_addonSlots.size(); ++i) {
        const int count = std::popcount(a_armorSlots & a_addonSlots[i]);
        if (count >= bestCount) best = static_cast<int>(i), bestCount = count;
    }
    return best;
}

// FNV damage threshold = Fallout 4 physical damage resistance (Fallout4.esm dtPhysical 060A87), rounded to whole
// points as the porting tool writes it (round(DT)).
inline std::uint32_t DTToPhysicalResistance(float a_dt) { return a_dt > 0.0f ? static_cast<std::uint32_t>(std::lround(a_dt)) : 0u; }

// FNV RACE DATA flags (1 playable, 2 child) -> Fallout 4 RACE flags (0x1 playable, 0x4 child).
inline std::uint32_t Fo4RaceFlags(std::uint32_t a_fnvMask) { return (a_fnvMask & 1u ? 0x1u : 0u) | (a_fnvMask & 2u ? 0x4u : 0u); }

// FNV material types (GetGroundMaterial): 0 stone, 1 cloth, 2 dirt, 3 glass, 4 grass, 5 metal, 6 organic, 7 skin,
// 8 water, 9 wood, 10-12 heavy stone/metal/wood, 13 chain, 14 snow, 15 elevator, 16 hollow metal, 17 sheet metal,
// 18 sand, 19 broken concrete, ... A Fallout 4 material name ("MaterialStoneTile") maps by its words; -1 when no
// word matches (the caller then tries the parent material type).
inline int FnvMaterial(std::string_view a_name)
{
    std::string name(a_name);
    for (auto& c : name) c = Lower(c);
    const auto has = [&](std::string_view w) { return name.find(w) != std::string::npos; };
    if (has("water")) return 8;
    if (has("snow") || has("ice")) return 14;
    if (has("sand")) return 18;
    if (has("grass")) return 4;
    if (has("dirt") || has("mud") || has("gravel")) return 2;
    if (has("glass")) return 3;
    if (has("chain")) return 13;
    if (has("sheetmetal")) return 17;
    if (has("hollow") && has("metal")) return 16;
    if (has("metal") || has("steel") || has("iron")) return has("heavy") ? 11 : 5;
    if (has("wood")) return has("heavy") ? 12 : 9;
    if (has("concrete") && has("broken")) return 19;
    if (has("stone") || has("concrete") || has("rock") || has("brick") || has("asphalt") || has("tile")) return has("heavy") ? 10 : 0;
    if (has("cloth") || has("carpet") || has("fabric") || has("rug")) return 1;
    if (has("skin")) return 7;
    if (has("organic") || has("flesh") || has("bone") || has("plant")) return 6;
    return -1;
}

// FNV creature types (0 animal, 1 mutated animal, 2 mutated insect, 3 abomination, 4 super mutant, 5 feral ghoul,
// 6 robot, 7 giant; -1 = not a creature) from Fallout 4 actor-type keywords, for actors the catalog has no value for.
inline int CreatureTypeFromKeywords(const auto& a_has)
{
    if (a_has("ActorTypeRobot") || a_has("ActorTypeTurret")) return 6;
    if (a_has("ActorTypeSuperMutant")) return 4;
    if (a_has("ActorTypeFeralGhoul")) return 5;
    if (a_has("ActorTypeNPC") || a_has("ActorTypeGhoul")) return -1;
    if (a_has("ActorTypeBug")) return 2;
    if (a_has("ActorTypeMirelurk") || a_has("ActorTypeDeathclaw")) return 1;
    if (a_has("ActorTypeAnimal") || a_has("ActorTypeCreature")) return 0;
    return -1;
}

// EXPL DATA flags: FNV and Fallout 4 share bits 1-8 (world orientation, knock down always / by formula, ignore LOS,
// push source only, ignore image space swap, chain, no controller vibration); Fallout 4 adds 9 placed object
// persists and 10 skip underwater tests. Flag 31 is the explosion's camera shake (1 = shakes, the default).
inline constexpr int kExplosionShakeFlag = 31;
inline bool IsExplosionDataFlag(int a_flag) { return a_flag >= 1 && a_flag <= 30; }

// FNV biped slot (0-19) -> Fallout 4 biped object index (slot - 30), -1 for
// FNV 2 (upper body, which lands on 33 and 36-40) and out-of-range slots.
inline int Fo4BipedIndex(int a_fnvSlot)
{
    constexpr int map[]{ 0, 0, -1, 4, 5, 25, 30, 24, 20, 16, 0, 17, 26, 27, 19, 20, 19, 11, 14, 15 };
    if (a_fnvSlot == 2) return 3;
    return a_fnvSlot >= 0 && a_fnvSlot < 20 ? map[a_fnvSlot] : -1;
}

// FNV sight FOV (degrees) <-> the Fallout 4 zoom FOV multiplier of the default world FOV.
inline float SightFovToMult(float a_fov, float a_defaultFov) { return a_defaultFov > 0.0f ? std::clamp(a_fov / a_defaultFov, 0.01f, 1.0f) : 1.0f; }
inline float MultToSightFov(float a_mult, float a_defaultFov) { return a_mult * a_defaultFov; }

// CompileScript: the porting tool turns each script file a mod ships under Data\nvse\plugins\scripts\ into a UDF
// script named by this rule ("EFOV\EFOV_SC2.txt" -> "FNVUDF:EFOV_EFOV_SC2"); Call lowers to that script's Call.
inline std::string UdfScriptName(std::string_view a_path)
{
    std::string path(a_path);
    std::replace(path.begin(), path.end(), '/', '\\');
    for (const std::string_view prefix : { "data\\", "nvse\\", "plugins\\", "scripts\\" })
        if (StartsWithI(path, prefix)) path.erase(0, prefix.size());
    if (const auto dot = path.rfind('.'); dot != std::string::npos && path.find('\\', dot) == std::string::npos) path.erase(dot);
    std::string out = "FNVUDF:";
    for (const char c : path) out += (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ? c : '_';
    return path.empty() ? std::string() : out;
}

// xNVSE GetWeaponAttackAnimation: the WEAP DNAM attack-animation byte as xNVSE's index (0 default, 1-6 Attack3-8,
// 7 left, 8 loop, 9 right, 10/11 spin 1/2, 12-16 throw 1-5, 17 Attack9, 18-20 throw 6-8, 21/22 place mine 1/2), -1
// for any other byte.
inline int FnvAttackAnimIndex(int a_raw)
{
    constexpr int raw[]{ 255, 38, 44, 50, 56, 62, 68, 26, 74, 32, 80, 86, 114, 120, 126, 132, 138, 144, 150, 156, 162, 102, 108 };
    for (int i = 0; i < static_cast<int>(std::size(raw)); ++i)
        if (raw[i] == a_raw) return i;
    return -1;
}

// ---- FNVFormData catalog ----------------------------------------------------------------------------------------
// Data\F4SE\Plugins\FusionPapyrus\FNVFormData\<plugin>.json, written by the porting tool for FNV record data Fallout 4
// records have no field for:
//   { "forms": { "FalloutNV.esm:0E3778": { "ReloadAnim": 1, "AttackAnim": 38, "SightFOV": 55.0, "ScopeModel": "x.nif",
//       "Models": ["world", "mod 1", "mod 2", "mod 1+2", "mod 3", "mod 1+3", "mod 2+3", "mod 1+2+3"],
//       "CreatureType": 4, "EquipType": 7, "ArmorRating": 1500, "SlotsMask": 4, "BipedMask": 4,
//       "WeaponFlags1": 2, "WeaponFlags2": 16 } } }
// Keys are "Plugin.ext:HEX" or "HEX:Plugin.ext"; a later file's entry replaces an earlier one field by field.
struct FormKey {
    std::string plugin;  // lowercased
    std::uint32_t id{};
    bool operator==(const FormKey&) const = default;
};

inline std::optional<FormKey> ParseFormKey(std::string_view a_text)
{
    const auto colon = a_text.find(':');
    if (colon == std::string_view::npos || a_text.find(':', colon + 1) != std::string_view::npos) return std::nullopt;
    auto left = a_text.substr(0, colon), right = a_text.substr(colon + 1);
    if (left.find('.') == std::string_view::npos) std::swap(left, right);
    if (left.empty() || right.empty() || right.size() > 8 || left.find('.') == std::string_view::npos) return std::nullopt;
    std::uint32_t id = 0;
    for (const char c : right) {
        const char l = Lower(c);
        const int digit = l >= '0' && l <= '9' ? l - '0' : l >= 'a' && l <= 'f' ? l - 'a' + 10 : -1;
        if (digit < 0) return std::nullopt;
        id = (id << 4) | static_cast<std::uint32_t>(digit);
    }
    std::string plugin(left);
    for (auto& c : plugin) c = Lower(c);
    return FormKey{ plugin, id };
}

struct FormData {
    std::optional<int> reloadAnim, attackAnim, creatureType;  // FNV DNAM bytes (reload 0-22, attack raw), CREA type
    std::optional<int> packageType;                            // PACK PKDT type (0 Find .. 16 Use Weapon)
    // ARMO / WEAP ETYP (-1 none .. 13), ARMO DNAM AR (hundredths), ARMO / ARMA BMDT slot mask and general flags,
    // WEAP DNAM Flags1 / Flags2: raw FNV values.
    std::optional<int> equipType, armorRating, slotsMask, bipedMask, weaponFlags1, weaponFlags2;
    std::optional<float> sightFov;
    std::optional<std::string> scopeModel;
    std::vector<std::string> models;  // index = FNV mod combination 0-7
};

inline void MergeFormData(FormData& a_into, const nlohmann::json& a_entry)
{
    if (!a_entry.is_object()) return;
    const auto integer = [&](const char* a_key, std::optional<int>& a_out) {
        if (const auto it = a_entry.find(a_key); it != a_entry.end() && it->is_number()) a_out = it->get<int>();
    };
    integer("ReloadAnim", a_into.reloadAnim);
    integer("AttackAnim", a_into.attackAnim);
    integer("CreatureType", a_into.creatureType);
    integer("PackageType", a_into.packageType);
    integer("EquipType", a_into.equipType);
    integer("ArmorRating", a_into.armorRating);
    integer("SlotsMask", a_into.slotsMask);
    integer("BipedMask", a_into.bipedMask);
    integer("WeaponFlags1", a_into.weaponFlags1);
    integer("WeaponFlags2", a_into.weaponFlags2);
    if (const auto it = a_entry.find("SightFOV"); it != a_entry.end() && it->is_number()) a_into.sightFov = it->get<float>();
    if (const auto it = a_entry.find("ScopeModel"); it != a_entry.end() && it->is_string()) a_into.scopeModel = it->get<std::string>();
    if (const auto it = a_entry.find("Models"); it != a_entry.end() && it->is_array()) {
        a_into.models.clear();
        for (const auto& model : *it) a_into.models.push_back(model.is_string() ? model.get<std::string>() : std::string());
    }
}

// Entries of one document; unparseable keys are skipped.
inline std::vector<std::pair<FormKey, nlohmann::json>> CatalogEntries(std::string_view a_text)
{
    std::vector<std::pair<FormKey, nlohmann::json>> out;
    const auto doc = nlohmann::json::parse(a_text, nullptr, false);
    if (!doc.is_object()) return out;
    const auto forms = doc.find("forms");
    if (forms == doc.end() || !forms->is_object()) return out;
    for (const auto& [key, value] : forms->items())
        if (const auto formKey = ParseFormKey(key)) out.emplace_back(*formKey, value);
    return out;
}
}

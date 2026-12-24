#pragma once

// Game-free parts of the render / sound / weather / light commands (src/JIPRender.cpp): FNV trait numbers mapped to
// Fallout 4 fields, value conversions with JIP's clamps, converted-asset paths and the live sound-instance table.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <mutex>
#include <numbers>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace fusionpapyrus::render::pure {

inline char Lower(char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c; }

inline bool StartsWithFolder(std::string_view a_path, std::string_view a_folder)
{
    if (a_path.size() <= a_folder.size() || a_path[a_folder.size()] != '\\') return false;
    for (std::size_t i = 0; i < a_folder.size(); ++i)
        if (Lower(a_path[i]) != Lower(a_folder[i])) return false;
    return true;
}

// A path a converted FNV script names (relative to Data\<root>, as FNV's SOUN FNAM / texture paths are) or a Fallout 4
// path, reduced to the part below Data\<root> where the porting tool put the file: FNV assets live under a per-game
// folder, so "fx\a.wav" becomes "fnv\fx\a.wav". A path already under a game root or a kept
// layout (sound: voice, b21legacy) is unchanged.
inline std::string LegacyRelativePath(std::string_view a_path, std::string_view a_root)
{
    std::string path(a_path);
    std::replace(path.begin(), path.end(), '/', '\\');
    std::string_view rest = path;
    while (!rest.empty() && (rest.front() == '\\' || rest.front() == ' ')) rest.remove_prefix(1);
    while (!rest.empty() && (rest.back() == ' ' || rest.back() == '\0')) rest.remove_suffix(1);
    if (StartsWithFolder(rest, "data")) rest.remove_prefix(5);
    if (StartsWithFolder(rest, a_root)) rest.remove_prefix(a_root.size() + 1);
    if (rest.empty()) return {};
    for (const std::string_view kept : { "fnv", "fo3", "voice", "b21legacy", "actors", "terrain" })
        if (StartsWithFolder(rest, kept)) return std::string(rest);
    return "fnv\\" + std::string(rest);
}

// Sound files are BSResource IDs (hashes) in Fallout 4, so a source file Fusion did not set itself comes back as this
// token; SetSoundSourceFile takes it back, so a script's Get-then-Set round trip copies the file exactly.
struct ResourceID {
    std::uint32_t file{ 0 };
    std::uint32_t ext{ 0 };
    std::uint32_t dir{ 0 };
    bool operator==(const ResourceID&) const = default;
};

inline std::string FormatResourceToken(const ResourceID& a_id)
{
    char text[40];
    std::snprintf(text, sizeof(text), "#res:%08X:%08X:%08X", a_id.file, a_id.ext, a_id.dir);
    return text;
}

inline std::optional<ResourceID> ParseResourceToken(std::string_view a_text)
{
    if (a_text.size() != 31 || a_text.substr(0, 5) != "#res:" || a_text[13] != ':' || a_text[22] != ':') return std::nullopt;
    const auto hex = [&](std::size_t a_at) -> std::optional<std::uint32_t> {
        std::uint32_t value = 0;
        for (std::size_t i = a_at; i < a_at + 8; ++i) {
            const char c = Lower(a_text[i]);
            const int digit = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
            if (digit < 0) return std::nullopt;
            value = value * 16 + static_cast<std::uint32_t>(digit);
        }
        return value;
    };
    const auto file = hex(5), ext = hex(14), dir = hex(23);
    if (!file || !ext || !dir) return std::nullopt;
    return ResourceID{ *file, *ext, *dir };
}

// ---- Sound traits (BGSStandardSoundDef playback data) ---------------------------------------------------------------
// FNV trait -> Fallout 4 field:
//   2 frequency adjustment %      -> cFrequencyShift (same percent; live instances get BSSoundHandle::SetFrequency)
//   3 static attenuation (dB)     -> usmBStaticAttenuation (mB, as FNV; live instances get SetStaticAttenuation)
//  12 priority                    -> ucPriority
//   0/1 min/max attenuation distance, 4/5 start/end hour, 6-10 attenuation curve, 11 reverb attenuation: Fallout 4
//   sounds take these from their output model and conditions, which other sounds share; not changed (Get returns 0).
struct SoundPlayback {
    std::int8_t frequencyShift{ 0 };
    std::uint8_t priority{ 0 };
    std::uint16_t staticAttenuation{ 0 };
};

inline bool SetSoundTrait(SoundPlayback& a_data, std::int32_t a_trait, float a_value)
{
    const auto value = static_cast<std::int32_t>(a_value);
    switch (a_trait) {
    case 2: a_data.frequencyShift = static_cast<std::int8_t>(std::clamp(value, -100, 100)); return true;
    case 3: {
        const auto db = std::abs(value);
        a_data.staticAttenuation = static_cast<std::uint16_t>(db > 100 ? 10000 : db * 100);
        return true;
    }
    case 12: a_data.priority = static_cast<std::uint8_t>(std::clamp(value, 0, 255)); return true;
    default: return false;
    }
}

inline float GetSoundTrait(const SoundPlayback& a_data, std::int32_t a_trait)
{
    switch (a_trait) {
    case 2: return a_data.frequencyShift;
    case 3: return a_data.staticAttenuation * -0.01f;
    case 12: return a_data.priority;
    default: return 0.0f;
    }
}

// BSGameSound::CalcInitialFrequency plays at (100 + shift) percent.
inline float FrequencyMultiplier(std::int8_t a_shift) { return (100.0f + a_shift) / 100.0f; }

// ---- Live sound instances -------------------------------------------------------------------------------------------
// Fallout 4 handles do not name their descriptor or reference, so the two engine calls every Sound.Play goes through
// (BSAudioManager::GetSoundHandle, BSSoundHandle::SetObjectToFollow) record them here. Keys are sound ids; values are
// raw pointers only ever compared, never dereferenced.
class SoundInstances {
public:
    void Add(std::uint32_t a_id, std::uintptr_t a_descriptor)
    {
        const std::scoped_lock guard(lock_);
        entries_[a_id] = { a_descriptor, 0 };
    }

    void Follow(std::uint32_t a_id, std::uintptr_t a_object)
    {
        const std::scoped_lock guard(lock_);
        if (const auto found = entries_.find(a_id); found != entries_.end()) found->second.object = a_object;
    }

    // Ids playing a_descriptor, following one of a_objects when any are given.
    std::vector<std::uint32_t> Find(std::uintptr_t a_descriptor, std::span<const std::uintptr_t> a_objects) const
    {
        std::vector<std::uint32_t> ids;
        const std::scoped_lock guard(lock_);
        for (const auto& [id, entry] : entries_) {
            if (entry.descriptor != a_descriptor) continue;
            if (!a_objects.empty() && std::find(a_objects.begin(), a_objects.end(), entry.object) == a_objects.end()) continue;
            ids.push_back(id);
        }
        return ids;
    }

    std::vector<std::uint32_t> Ids() const
    {
        std::vector<std::uint32_t> ids;
        const std::scoped_lock guard(lock_);
        ids.reserve(entries_.size());
        for (const auto& [id, entry] : entries_) ids.push_back(id);
        return ids;
    }

    void Remove(std::span<const std::uint32_t> a_ids)
    {
        const std::scoped_lock guard(lock_);
        for (const auto id : a_ids) entries_.erase(id);
    }

    std::size_t Size() const
    {
        const std::scoped_lock guard(lock_);
        return entries_.size();
    }

private:
    struct Entry {
        std::uintptr_t descriptor;
        std::uintptr_t object;
    };
    mutable std::mutex lock_;
    std::unordered_map<std::uint32_t, Entry> entries_;
};

// ---- Grass traits (TESGrass::GRASS_DATA, the same DATA layout as FNV's GRAS) ----------------------------------------
// 0 density, 1 min slope, 2 max slope, 3 units from water, 4 water type, 5 position range, 6 height range,
// 7 color range, 8 wave period, 9 flags (vertex lighting 1, uniform scaling 2, fit to slope 4). JIP's clamps.
struct GrassData {
    std::int32_t density{ 0 };
    std::int32_t minSlope{ 0 };
    std::int32_t maxSlope{ 0 };
    std::int32_t waterDistance{ 0 };
    std::int32_t waterType{ 0 };
    float positionRange{ 0 };
    float heightRange{ 0 };
    float colorRange{ 0 };
    float wavePeriod{ 0 };
    std::int32_t flags{ 0 };
};

inline bool SetGrassTrait(GrassData& a_data, std::int32_t a_trait, float a_value)
{
    if (a_value < 0) return false;
    const auto value = static_cast<std::int32_t>(a_value);
    switch (a_trait) {
    case 0: a_data.density = std::min(value, 100); return true;
    case 1: a_data.minSlope = std::min(value, a_data.maxSlope); return true;
    case 2: a_data.maxSlope = std::clamp(value, a_data.minSlope, 90); return true;
    case 3: a_data.waterDistance = std::min(value, 65535); return true;
    case 4: a_data.waterType = std::min(value, 7); return true;
    case 5: a_data.positionRange = a_value; return true;
    case 6: a_data.heightRange = a_value; return true;
    case 7: a_data.colorRange = a_value; return true;
    case 8: a_data.wavePeriod = a_value; return true;
    case 9: a_data.flags = std::min(value, 7); return true;
    default: return false;
    }
}

// ---- Light traits (TESObjectLIGH) -------------------------------------------------------------------------------------
// 0 radius, 1-3 red/green/blue (OBJ_LIGH color bytes 0-2), 4 falloff exponent, 5 FOV, 6 fade.
struct LightData {
    std::uint32_t radius{ 0 };
    std::uint32_t color{ 0 };
    float falloff{ 0 };
    float fov{ 0 };
    float fade{ 0 };
};

inline bool SetLightTrait(LightData& a_data, std::int32_t a_trait, float a_value)
{
    switch (a_trait) {
    case 0: a_data.radius = static_cast<std::uint32_t>(std::max(0, static_cast<std::int32_t>(a_value))); return true;
    case 1:
    case 2:
    case 3: {
        const auto shift = 8 * (a_trait - 1);
        const auto byte = static_cast<std::uint32_t>(std::clamp(static_cast<std::int32_t>(a_value), 0, 255));
        a_data.color = (a_data.color & ~(0xFFu << shift)) | (byte << shift);
        return true;
    }
    case 4: a_data.falloff = a_value; return true;
    case 5: a_data.fov = a_value; return true;
    case 6: a_data.fade = a_value; return true;
    default: return false;
    }
}

// ---- Weather traits (GetWeatherTraitNumeric) --------------------------------------------------------------------------
// FNV trait -> Fallout 4 TESWeather field:
//   0-3 cloud layer speed      -> cloudLayerSpeedX[0-3] / 2550 (Fallout 4 has a signed X/Y speed per layer; X taken)
//   4 wind speed               -> weatherData[0] / 255
//   5 transition delta         -> weatherData[3] * 0.001
//   6-12 sun glare, sun damage, precipitation begin/end, thunder begin/end, thunder frequency -> weatherData[4-10] / 255
//   13 classification          -> weatherData[11] & 0xF (pleasant 1, cloudy 2, rainy 4, snow 8: FNV's flags)
//   14 lightning color         -> weatherData[12-14] as RRRGGGBBB
//   15-20 fog day near/far, night near/far, day/night power -> fogData[0-5]
struct WeatherView {
    std::array<std::int8_t, 4> cloudSpeedX{};
    std::array<std::uint8_t, 20> data{};
    std::array<float, 6> fog{};
};

inline std::optional<double> WeatherTrait(const WeatherView& a_weather, std::int32_t a_trait)
{
    if (a_trait >= 0 && a_trait <= 3) return a_weather.cloudSpeedX[a_trait] / 2550.0;
    if (a_trait == 4) return a_weather.data[0] / 255.0;
    if (a_trait == 5) return a_weather.data[3] * 0.001;
    if (a_trait >= 6 && a_trait <= 12) return a_weather.data[a_trait - 2] / 255.0;
    if (a_trait == 13) return a_weather.data[11] & 0xF;
    if (a_trait == 14) return a_weather.data[12] * 1000000.0 + a_weather.data[13] * 1000.0 + a_weather.data[14];
    if (a_trait >= 15 && a_trait <= 20) return a_weather.fog[a_trait - 15];
    return std::nullopt;
}

// Sky::UpdateWind turns the weather's direction in degrees into radians in [0, 2pi).
inline float WindAngle(float a_degrees)
{
    constexpr auto twoPi = 2.0f * std::numbers::pi_v<float>;
    float angle = std::fmod(a_degrees * std::numbers::pi_v<float> / 180.0f, twoPi);
    return angle < 0 ? angle + twoPi : angle;
}

// Real seconds of a weather transition as the game hours Sky::UpdateWeather measures it in.
inline float TransitionHours(float a_seconds, float a_timeScale) { return a_seconds * a_timeScale / 3600.0f; }

// ---- Image space modifier traits ---------------------------------------------------------------------------------------
// JIP trait -> Fallout 4 TESImageSpaceModifier field. 3-46 are FNV's 44 data floats; only the two FNV and Fallout 4
// share by name are mapped (45 blur radius, 46 double vision); the HDR / cinematic pairs (3-44) follow a different
// order in Fallout 4's 21 mult/add pairs and are left alone. 47-54 (tint / fade colors) are not mapped.
// 55-63 follow FNV's IMAD DNAM float order: radial blur strength, ramp up, start, DoF strength, distance, range,
// radial blur ramp down, down start, motion blur strength.
enum class ImadField {
    kNone,
    kDuration,
    kCenterX,
    kCenterY,
    kBlur,
    kDoubleVision,
    kRadialStrength,
    kRadialRampUp,
    kRadialStart,
    kDofStrength,
    kDofDistance,
    kDofRange,
    kRadialRampDown,
    kRadialDownStart,
    kMotionBlur,
    kAnimatable,
    kRadialUseTarget,
    kDofUseTarget,
    kDofMode,
};

inline ImadField ImadTrait(std::int32_t a_trait)
{
    switch (a_trait) {
    case 0: return ImadField::kDuration;
    case 1: return ImadField::kCenterX;
    case 2: return ImadField::kCenterY;
    case 45: return ImadField::kBlur;
    case 46: return ImadField::kDoubleVision;
    case 55: return ImadField::kRadialStrength;
    case 56: return ImadField::kRadialRampUp;
    case 57: return ImadField::kRadialStart;
    case 58: return ImadField::kDofStrength;
    case 59: return ImadField::kDofDistance;
    case 60: return ImadField::kDofRange;
    case 61: return ImadField::kRadialRampDown;
    case 62: return ImadField::kRadialDownStart;
    case 63: return ImadField::kMotionBlur;
    case 64: return ImadField::kAnimatable;
    case 65: return ImadField::kRadialUseTarget;
    case 66: return ImadField::kDofUseTarget;
    case 67: return ImadField::kDofMode;
    default: return ImadField::kNone;
    }
}

// A Fallout 4 modifier value is a keyframed curve where FNV had one number: the trait reads as the curve's peak, and
// setting it scales the curve to the new peak (a Get-then-Set restores it exactly); a flat-zero curve becomes flat v.
inline float CurvePeak(std::span<const float> a_values)
{
    float peak = 0;
    for (const auto v : a_values)
        if (std::abs(v) > std::abs(peak)) peak = v;
    return peak;
}

// The factor every key (and tangent) is multiplied by, or nullopt when the keys must be set flat to a_value.
inline std::optional<float> CurveScale(std::span<const float> a_values, float a_value)
{
    const auto peak = CurvePeak(a_values);
    if (peak == 0) return std::nullopt;
    return a_value / peak;
}

// ---- Game volume (FNV volume slot -> Fallout 4 sound category, Fallout4.esm FormIDs) --------------------------------
// 0 master, 1 footsteps (player footsteps category), 2 voice, 3 effects, 4 music, 5 radio.
inline constexpr std::array<std::uint32_t, 6> kVolumeCategories{ 0x0EB803, 0x0F5FFC, 0x0876BB, 0x0172A1, 0x071E64, 0x021B16 };

// ---- Weapon sounds (GetWeaponSound slot -> Fallout 4 field) -----------------------------------------------------------
enum class WeaponSound { kNone, kAttack, kAttack2D, kAttackLoop, kAttackFail, kIdle, kEquip, kUnequip, kPickup, kPutdown };

// 0 shoot 3D and 1 shoot distant -> attack (Fallout 4 has one 3D attack sound), 2 shoot 2D, 3 shoot 3D looping,
// 4 melee swing / no ammo -> attack fail, 5 block -> none, 6 idle, 7 equip, 8 unequip, 9-11 mod (silenced) sounds -> none
// (Fallout 4 swaps sounds through OMODs), 12 pickup, 13 putdown.
inline WeaponSound WeaponSoundSlot(std::int32_t a_slot)
{
    constexpr std::array slots{ WeaponSound::kAttack, WeaponSound::kAttack, WeaponSound::kAttack2D, WeaponSound::kAttackLoop,
        WeaponSound::kAttackFail, WeaponSound::kNone, WeaponSound::kIdle, WeaponSound::kEquip, WeaponSound::kUnequip,
        WeaponSound::kNone, WeaponSound::kNone, WeaponSound::kNone, WeaponSound::kPickup, WeaponSound::kPutdown };
    return a_slot >= 0 && a_slot < static_cast<std::int32_t>(slots.size()) ? slots[a_slot] : WeaponSound::kNone;
}

// ---- Effect item traits (SetNthEffectTraitNumeric): 0 magnitude, 1 area, 2 duration; 3 (range) is read-only in JIP.
struct EffectData {
    float magnitude{ 0 };
    std::int32_t area{ 0 };
    std::int32_t duration{ 0 };
};

inline bool SetEffectTrait(EffectData& a_data, std::int32_t a_trait, float a_value)
{
    // JIP reads the value as an unsigned integer.
    const auto value = static_cast<std::uint32_t>(static_cast<std::int64_t>(a_value));
    switch (a_trait) {
    case 0: a_data.magnitude = static_cast<float>(value); return true;
    case 1: a_data.area = static_cast<std::int32_t>(value); return true;
    case 2: a_data.duration = static_cast<std::int32_t>(value); return true;
    default: return false;
    }
}

// ---- Material traits (SetMaterialPropertyValue) -----------------------------------------------------------------------
// 0-2 specular RGB, 3-5 emissive RGB, 6 glossiness -> smoothness (FNV glossiness / 100, clamped 0-1), 7 alpha (the
// shape's shader-property alpha), 8 emissive multiplier.
inline float GlossToSmoothness(float a_gloss) { return std::clamp(a_gloss / 100.0f, 0.0f, 1.0f); }
}

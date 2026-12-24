#pragma once

// Host-testable parts of Fusion:Geck's FO3/FNV gap natives (src/GeckGaps.cpp).
#include <algorithm>
#include <array>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace fusionpapyrus::geck::gaps::pure {

// ---- Legacy actor values (Responsibility, Mood) -----------------------------------------------------------------

// Fallout4.esm AnimFaceArchetype keywords by FO3/FNV Mood: 0 neutral, 1 afraid, 2 annoyed (Irritated), 3 cocky
// (Confident), 4 drugged (Tired), 5 pleasant (Friendly), 6 angry, 7 sad.
inline constexpr std::array<std::uint32_t, 8> kMoodFaceArchetypes{ 0x0D755D, 0x0FA84B, 0x0C8670, 0x0C866C,
                                                                   0x0FA850, 0x0C866F, 0x0FA84A, 0x0FA848 };

inline std::optional<std::uint32_t> MoodFaceArchetype(float mood)
{
    if (!(mood >= 0.0F && mood < static_cast<float>(kMoodFaceArchetypes.size()))) return std::nullopt;
    return kMoodFaceArchetypes[static_cast<std::size_t>(mood)];
}

// Names compare case-insensitively, as GECK actor value names do.
inline std::string LegacyAvName(std::string_view name)
{
    std::string key{ name };
    std::ranges::transform(key, key.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return key;
}

inline bool IsMood(std::string_view name) { return LegacyAvName(name) == "mood"; }

// (actor FormID, lower-case name) -> value.
using LegacyAvs = std::map<std::pair<std::uint32_t, std::string>, float>;

inline float GetLegacyAv(const LegacyAvs& avs, std::uint32_t actor, std::string_view name)
{
    auto key = std::pair{ actor, LegacyAvName(name) };
    if (const auto it = avs.find(key); it != avs.end()) return it->second;
    return key.second == "responsibility" ? 50.0F : 0.0F;
}

inline void SetLegacyAv(LegacyAvs& avs, std::uint32_t actor, std::string_view name, float value)
{
    avs[{ actor, LegacyAvName(name) }] = value;
}

// The new value.
inline float ModLegacyAv(LegacyAvs& avs, std::uint32_t actor, std::string_view name, float amount)
{
    const float value = GetLegacyAv(avs, actor, name) + amount;
    SetLegacyAv(avs, actor, name, value);
    return value;
}

// Co-save LGAV: per value u32 actor, u16 name length, name bytes, f32 value.
inline std::vector<std::byte> EncodeLegacyAvs(const LegacyAvs& avs)
{
    std::vector<std::byte> bytes;
    const auto put = [&bytes](const void* data, std::size_t size) {
        const auto* begin = static_cast<const std::byte*>(data);
        bytes.insert(bytes.end(), begin, begin + size);
    };
    for (const auto& [key, value] : avs) {
        const auto length = static_cast<std::uint16_t>(key.second.size());
        put(&key.first, sizeof(key.first));
        put(&length, sizeof(length));
        put(key.second.data(), length);
        put(&value, sizeof(value));
    }
    return bytes;
}

// False when the record is truncated; the values read before that are kept.
inline bool DecodeLegacyAvs(const std::vector<std::byte>& bytes, LegacyAvs& out)
{
    std::size_t at{};
    const auto take = [&](void* target, std::size_t size) {
        if (at + size > bytes.size()) return false;
        std::memcpy(target, bytes.data() + at, size);
        at += size;
        return true;
    };
    while (at < bytes.size()) {
        std::uint32_t actor{};
        std::uint16_t length{};
        std::string name;
        float value{};
        if (!take(&actor, sizeof(actor)) || !take(&length, sizeof(length))) return false;
        name.resize(length);
        if (!take(name.data(), length) || !take(&value, sizeof(value))) return false;
        out[{ actor, std::move(name) }] = value;
    }
    return true;
}

// ---- Owner hits -------------------------------------------------------------------------------------------------

// An item whose scripts get OnHit for every hit its owner lands with its weapon (co-save OHIT, written as is).
struct OwnerHit
{
    std::uint64_t item{};    // script object handle (in-world reference or inventory item)
    std::uint32_t owner{};   // actor FormID
    std::uint32_t weapon{};  // the item's base FormID, compared with TESHitEvent::sourceFormID
    bool operator==(const OwnerHit&) const = default;
};
static_assert(sizeof(OwnerHit) == 16);

// One registration per item; registering again moves it to the new owner.
inline void RegisterOwnerHit(std::vector<OwnerHit>& hits, const OwnerHit& hit)
{
    std::erase_if(hits, [&](const OwnerHit& h) { return h.item == hit.item; });
    hits.push_back(hit);
}

inline void UnregisterOwnerHit(std::vector<OwnerHit>& hits, std::uint64_t item)
{
    std::erase_if(hits, [&](const OwnerHit& h) { return h.item == item; });
}

inline std::vector<std::uint64_t> OwnerHitItems(const std::vector<OwnerHit>& hits, std::uint32_t owner, std::uint32_t weapon)
{
    std::vector<std::uint64_t> items;
    for (const auto& hit : hits) {
        if (hit.owner == owner && hit.weapon == weapon) items.push_back(hit.item);
    }
    return items;
}

inline std::optional<std::uint32_t> OwnerOf(const std::vector<OwnerHit>& hits, std::uint64_t item)
{
    for (const auto& hit : hits) {
        if (hit.item == item) return hit.owner;
    }
    return std::nullopt;
}

// FormID pairs (water remaps from -> to, action refs activated -> activator), co-saved as is.
struct FormPair
{
    std::uint32_t first{};
    std::uint32_t second{};
};
static_assert(sizeof(FormPair) == 8);
}

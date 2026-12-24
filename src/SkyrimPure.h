#pragma once

// Game-free parts of Fusion:Skyrim, so tests/ can check them on the host.
#include <array>
#include <cstdint>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace fusionpapyrus::skyrim::pure {

// Skyrim's words of power and per-actor shouts, by form ID (Fallout 4 has neither).
struct ShoutBook
{
    static constexpr std::uint32_t kKnown = 1;
    static constexpr std::uint32_t kUnlocked = 2;

    std::map<std::uint32_t, std::uint32_t> words;                  // word -> kKnown | kUnlocked
    std::map<std::uint32_t, std::set<std::uint32_t>> shouts;       // actor -> known shouts
    std::map<std::uint32_t, std::uint32_t> equipped;               // actor -> shout

    void Teach(std::uint32_t word) { words[word] |= kKnown; }
    void Unlock(std::uint32_t word) { words[word] |= kKnown | kUnlocked; }
    bool IsKnown(std::uint32_t word) const
    {
        const auto it = words.find(word);
        return it != words.end() && (it->second & kKnown) != 0;
    }
    bool IsUnlocked(std::uint32_t word) const
    {
        const auto it = words.find(word);
        return it != words.end() && (it->second & kUnlocked) != 0;
    }

    bool Add(std::uint32_t actor, std::uint32_t shout) { return shouts[actor].insert(shout).second; }
    bool Knows(std::uint32_t actor, std::uint32_t shout) const
    {
        const auto it = shouts.find(actor);
        return it != shouts.end() && it->second.contains(shout);
    }
    bool Remove(std::uint32_t actor, std::uint32_t shout)
    {
        Unequip(actor, shout);
        const auto it = shouts.find(actor);
        return it != shouts.end() && it->second.erase(shout) != 0;
    }
    void Equip(std::uint32_t actor, std::uint32_t shout) { equipped[actor] = shout; }
    void Unequip(std::uint32_t actor, std::uint32_t shout)
    {
        if (const auto it = equipped.find(actor); it != equipped.end() && it->second == shout) equipped.erase(it);
    }
    std::uint32_t Equipped(std::uint32_t actor) const
    {
        const auto it = equipped.find(actor);
        return it == equipped.end() ? 0 : it->second;
    }

    // Co-save rows: words as (word, flags); shouts as (actor, shout, equipped).
    std::vector<std::pair<std::uint32_t, std::uint32_t>> WordRows() const { return { words.begin(), words.end() }; }
    std::vector<std::array<std::uint32_t, 3>> ShoutRows() const
    {
        std::vector<std::array<std::uint32_t, 3>> rows;
        for (const auto& [actor, known] : shouts) {
            for (const auto shout : known) rows.push_back({ actor, shout, Equipped(actor) == shout ? 1u : 0u });
        }
        // An equipped shout the actor does not know (EquipShout without AddShout) still round-trips.
        for (const auto& [actor, shout] : equipped) {
            if (!Knows(actor, shout)) rows.push_back({ actor, shout, 2u });
        }
        return rows;
    }
    void LoadShoutRow(std::uint32_t actor, std::uint32_t shout, std::uint32_t flags)
    {
        if (flags != 2) shouts[actor].insert(shout);
        if (flags != 0) equipped[actor] = shout;
    }
    bool operator==(const ShoutBook&) const = default;
};

// Seconds of cooldown left from a set duration and the seconds since it was set.
inline float RecoveryLeft(float duration, float elapsed) { return duration > elapsed ? duration - elapsed : 0.0f; }

// Skyrim's biped slot number (30..61) as Fallout 4's biped object index, or -1.
inline int BipedIndex(int slot) { return slot >= 30 && slot <= 61 ? slot - 30 : -1; }

// ---- player controls -------------------------------------------------------------------------------------------
// Fallout 4's InputEnableLayer.DisablePlayerControls takes Skyrim's first eight flags in Skyrim's order; its native
// maps them to user events movement 0x401 (movement | jumping), fighting 0x40, looking 0x2,
// sneaking 0x80, menu 0x100 (main four) and other events camera switch 0x8, activate 0x2, journal tabs 0x1. Skyrim
// has no VATS or favorites flag: VATS is a fighting control, the favorites menu a menu control.
struct ControlBits
{
    std::uint32_t user{};
    std::uint32_t other{};
};
inline constexpr std::uint32_t kOtherJournalTabs = 0x1, kOtherActivate = 0x2, kOtherPOV = 0x8, kOtherVATS = 0x10, kOtherFavorites = 0x20;

inline ControlBits SkyrimControls(bool movement, bool fighting, bool looking, bool sneaking, bool menu, bool activate, bool journalTabs)
{
    ControlBits bits;
    if (movement) bits.user |= 0x401;
    if (fighting) {
        bits.user |= 0x40;
        bits.other |= kOtherVATS;
    }
    if (looking) bits.user |= 0x2;
    if (sneaking) bits.user |= 0x80;
    if (menu) {
        bits.user |= 0x100;
        bits.other |= kOtherFavorites;
    }
    if (activate) bits.other |= kOtherActivate;
    if (journalTabs) bits.other |= kOtherJournalTabs;
    return bits;
}

// Skyrim's one global control state. The camera switch is locked per aiDisablePOVType (0 script, 1 werewolf, ...):
// it stays disabled until every system that disabled it enables it with its own type.
struct PlayerControls
{
    ControlBits disabled;
    std::uint32_t povLocks{};

    static std::uint32_t PovBit(std::int32_t type) { return 1u << (type >= 0 && type < 32 ? type : 0); }
    void Disable(const ControlBits& bits, bool camSwitch, std::int32_t povType)
    {
        disabled.user |= bits.user;
        disabled.other |= bits.other;
        if (camSwitch) povLocks |= PovBit(povType);
    }
    void Enable(const ControlBits& bits, bool camSwitch, std::int32_t povType)
    {
        disabled.user &= ~bits.user;
        disabled.other &= ~bits.other;
        if (camSwitch) povLocks &= ~PovBit(povType);
    }
    ControlBits Effective() const { return { disabled.user, disabled.other | (povLocks ? kOtherPOV : 0u) }; }
    std::array<std::uint32_t, 3> Row() const { return { disabled.user, disabled.other, povLocks }; }
    void Load(const std::array<std::uint32_t, 3>& row)
    {
        disabled = { row[0], row[1] };
        povLocks = row[2];
    }
};
// The flags the Skyrim layer manages (everything Fallout 4's DisablePlayerControls can set, minus running).
inline constexpr ControlBits kManagedControls{ 0x401 | 0x40 | 0x2 | 0x80 | 0x100,
    kOtherJournalTabs | kOtherActivate | kOtherPOV | kOtherVATS | kOtherFavorites };

// ---- update and line-of-sight registrations --------------------------------------------------------------------
// Skyrim registers the form, alias or effect (its VM handle) and sends the event to every script bound to it. Fusion
// starts a Fallout 4 timer on each bound script with these ids; the converted OnTimer / OnTimerGameTime re-arms the
// repeating ones (RearmUpdate). A single and a repeating update do not interfere, as in Skyrim.
inline constexpr std::uint32_t kSingleUpdate = 0x53550001, kRepeatUpdate = 0x53550002;
inline constexpr std::uint32_t kSingleGameUpdate = 0x53550003, kRepeatGameUpdate = 0x53550004;

struct UpdateBook
{
    struct Repeat
    {
        float seconds{};  // real-time interval, 0 = none
        float hours{};    // game-time interval, 0 = none
        bool operator==(const Repeat&) const = default;
    };
    std::map<std::uint64_t, Repeat> repeats;  // handle -> intervals

    void Set(std::uint64_t handle, bool gameTime, float interval) { (gameTime ? repeats[handle].hours : repeats[handle].seconds) = interval; }
    void Clear(std::uint64_t handle, bool gameTime)
    {
        const auto it = repeats.find(handle);
        if (it == repeats.end()) return;
        (gameTime ? it->second.hours : it->second.seconds) = 0.0f;
        if (it->second == Repeat{}) repeats.erase(it);
    }
    // The interval to re-arm timer a_id with on handle, 0 when that id is not a registered repeating update.
    float Rearm(std::uint64_t handle, std::uint32_t id) const
    {
        const auto it = repeats.find(handle);
        if (it == repeats.end()) return 0.0f;
        return id == kRepeatUpdate ? it->second.seconds : id == kRepeatGameUpdate ? it->second.hours : 0.0f;
    }
    bool operator==(const UpdateBook&) const = default;
};

// Repeating RegisterForLOS registrations: (handle, viewer form, target form).
using LosKey = std::tuple<std::uint64_t, std::uint32_t, std::uint32_t>;

// ---- co-save bytes ---------------------------------------------------------------------------------------------
template <class T>
void Put(std::string& out, const T& value)
{
    out.append(reinterpret_cast<const char*>(&value), sizeof(T));
}
template <class T>
bool Take(std::string_view& in, T& value)
{
    if (in.size() < sizeof(T)) return false;
    std::memcpy(&value, in.data(), sizeof(T));
    in.remove_prefix(sizeof(T));
    return true;
}

inline std::string SaveUpdates(const UpdateBook& book)
{
    std::string out;
    for (const auto& [handle, repeat] : book.repeats) {
        Put(out, handle);
        Put(out, repeat.seconds);
        Put(out, repeat.hours);
    }
    return out;
}
template <class ResolveHandle>
bool LoadUpdates(std::string_view in, ResolveHandle resolve, UpdateBook& book)
{
    std::uint64_t handle{};
    UpdateBook::Repeat repeat;
    while (Take(in, handle) && Take(in, repeat.seconds) && Take(in, repeat.hours)) {
        if (const auto h = resolve(handle)) book.repeats[h] = repeat;
    }
    return in.empty();
}

inline std::string SaveLos(const std::set<LosKey>& los)
{
    std::string out;
    for (const auto& [handle, viewer, target] : los) {
        Put(out, handle);
        Put(out, viewer);
        Put(out, target);
    }
    return out;
}
template <class ResolveHandle, class ResolveForm>
bool LoadLos(std::string_view in, ResolveHandle handleOf, ResolveForm formOf, std::set<LosKey>& los)
{
    std::uint64_t handle{};
    std::uint32_t viewer{}, target{};
    while (Take(in, handle) && Take(in, viewer) && Take(in, target)) {
        const auto h = handleOf(handle);
        const auto v = formOf(viewer), t = formOf(target);
        if (h && v && t) los.emplace(h, v, t);
    }
    return in.empty();
}

// ---- achievements ----------------------------------------------------------------------------------------------
// The player's unlocked Skyrim achievement ids, one per line (the account-wide store standing in for the platform's).
inline std::set<std::int32_t> ParseAchievements(std::string_view text)
{
    std::set<std::int32_t> ids;
    std::int32_t value = 0;
    bool digits = false;
    for (const char c : text) {
        if (c >= '0' && c <= '9') {
            value = value * 10 + (c - '0');
            digits = true;
        } else {
            if (digits) ids.insert(value);
            value = 0;
            digits = false;
        }
    }
    if (digits) ids.insert(value);
    return ids;
}

// ---- stats -----------------------------------------------------------------------------------------------------
// MiscStatManager::MISC_STAT_TYPE.
enum class StatType : std::int32_t { kGeneral = 0, kQuest = 1, kCombat = 2, kCrafting = 3, kCrime = 4, kNotShown = 7 };
struct Stat
{
    const char* name;
    StatType type;
};
// Skyrim stats its scripts increment or query that Fallout 4 lacks (Locks Picked, Pockets Picked, Side Quests
// Completed and Intimidations are Fallout 4 stats already). Registered with Fallout 4's own stat manager, they take
// Game.IncrementStat / QueryStat, OnTrackedStatsEvent, the save and the Pip-Boy stat list like any other.
inline constexpr Stat kSkyrimStats[] = {
    { "Horses Owned", StatType::kGeneral }, { "Houses Owned", StatType::kGeneral }, { "Stores Invested In", StatType::kGeneral },
    { "Standing Stones Found", StatType::kGeneral }, { "Nirnroots Found", StatType::kGeneral }, { "Wings Plucked", StatType::kGeneral },
    { "Persuasions", StatType::kGeneral }, { "Bribes", StatType::kGeneral }, { "Brawls Won", StatType::kGeneral },
    { "Diseases Contracted", StatType::kGeneral }, { "Necks Bitten", StatType::kGeneral }, { "Vampirism Cures", StatType::kGeneral },
    { "Werewolf Transformations", StatType::kGeneral }, { "Questlines Completed", StatType::kQuest },
    { "Magic Items Made", StatType::kCrafting }, { "Potions Mixed", StatType::kCrafting }, { "Poisons Mixed", StatType::kCrafting },
    { "Weapons Made", StatType::kCrafting }, { "Armor Made", StatType::kCrafting }, { "Days Jailed", StatType::kCrime },
    { "Eastmarch Bounty", StatType::kCrime }, { "Falkreath Bounty", StatType::kCrime }, { "Haafingar Bounty", StatType::kCrime },
    { "Hjaalmarch Bounty", StatType::kCrime }, { "The Pale Bounty", StatType::kCrime }, { "The Reach Bounty", StatType::kCrime },
    { "The Rift Bounty", StatType::kCrime }, { "Whiterun Bounty", StatType::kCrime }, { "Winterhold Bounty", StatType::kCrime },
    { "NumVampirePerks", StatType::kNotShown }, { "NumWerewolfPerks", StatType::kNotShown },
};

}

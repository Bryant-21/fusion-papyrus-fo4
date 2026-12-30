#pragma once

// Game-free parts of Fusion:Geck, so tests/ can check them on the host.
#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <map>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace fusionpapyrus::geck::pure {

// How long force greets wait for a conversation between two NPCs: from its start until a line ends that no reply follows.
// Counts SpokenLine's ticks.
struct ConversationHold
{
    // Each line holds it this long again (a line whose end never comes must not hold it for good), and some
    // conversations loop: no greeting may wait for those longer than kTotalLimit.
    static constexpr int kLimit = 150;
    static constexpr int kTotalLimit = 600;
    static constexpr int kReplyLimit = 20;

    int left{};
    int total{};
    int quiet{};
    bool speaking{};

    void Start() { *this = { .left = kLimit, .total = kTotalLimit, .speaking = true }; }
    void Line()
    {
        speaking = true;
        if (left > 0) left = std::min(kLimit, total);
    }
    void Ended()
    {
        speaking = false;
        quiet = 0;
    }
    bool Tick()
    {
        if (left > 0) --left;
        if (total > 0) --total;
        if (!speaking && ++quiet > kReplyLimit) left = 0;
        return left > 0;
    }
};

// A script's StartConversation with the player, until its talk opens: an activation whenever the player can talk,
// then a wait for the dialogue menu, a few at most. One FO4 will not open stays owed to the player's next talk.
struct OwedTalk
{
    static constexpr int kTickMs = 250;
    static constexpr int kMaxAttempts = 3;
    static constexpr int kOpenWait = 8;
    static constexpr int kQuietTicks = 8;

    std::uint32_t gate{};
    int made{};
    int wait{};
    int quiet{};
    bool apart{};
    bool said{};

    // talking: the player is in this speaker's conversation. Only one that opens after the call counts: a result script
    // of the conversation the player is in owes the next one.
    bool Opened(bool talking)
    {
        if (talking) return apart;
        apart = true;
        return false;
    }

    // FO4 speaks a greeting without choices with no dialogue menu, so Opened never sees that talk: its line starting
    // settles it. It stays known until the line is over and its result script ran, as scripts repeat the call till then.
    bool Over(bool speaking)
    {
        if (!said) return false;
        quiet = speaking ? 0 : quiet + 1;
        return quiet >= kQuietTicks;
    }

    // True: activate the speaker now.
    bool Tick(bool canTalk)
    {
        if (said) return false;
        if (wait > 0) {
            --wait;
            return false;
        }
        if (!canTalk || made >= kMaxAttempts) return false;
        ++made;
        wait = kOpenWait;
        return true;
    }
};

// Quests a GECK script stopped while the player was in a conversation. FO3/FNV keep a conversation's choices when a
// result script stops their quest; FO4's conditions drop them at once. So the stops wait until the player has been
// out of conversation for kQuietTicks in a row, and a talk whose dialogue menu closes and reopens does not end them.
struct QuestStops
{
    static constexpr int kTickMs = 100;
    static constexpr int kQuietTicks = 20;

    std::vector<std::uint32_t> quests;
    int quiet{};

    void Add(std::uint32_t quest)
    {
        if (!Has(quest)) quests.push_back(quest);
    }
    bool Has(std::uint32_t quest) const { return std::ranges::find(quests, quest) != quests.end(); }
    // The quests to stop now, in the order they were stopped.
    std::vector<std::uint32_t> Tick(bool talking)
    {
        quiet = talking ? 0 : quiet + 1;
        if (quiet < kQuietTicks) return {};
        quiet = 0;
        return std::exchange(quests, {});
    }
};

// A converted force greet FO4 counted as done when it only queued its greeting, which the engine can still drop
// (speaker still counts as talking, its last line still loading). FO3's force greet waits until the greeting is
// said, so a greeting that never began is queued again once the player is free. Times count unpaused ticks.
struct ForceGreetRetry
{
    static constexpr int kTickMs = 250;
    static constexpr int kStartLimit = 6;
    static constexpr int kTalkLimit = 8;
    static constexpr int kMaxRetries = 3;

    enum class Act { kNone, kDropped, kRetry, kForget };

    std::uint32_t package{};
    std::uint32_t topic{};
    std::uint32_t info{};
    int ticks{};
    int talking{};
    int retries{};
    bool queued{ true };
    bool plain{ false };  // a speaker without answers: said once the package is over

    // The player waits as long as FO3 makes the greet wait; the speaker's own line only a while, as FO4's force
    // greet cuts it.
    Act Tick(bool playerBusy, bool speakerTalking)
    {
        if (queued) {
            if (++ticks < kStartLimit) return Act::kNone;
            queued = false;
            return retries < kMaxRetries ? Act::kDropped : Act::kForget;
        }
        if (playerBusy) return Act::kNone;
        if (speakerTalking && ++talking <= kTalkLimit) return Act::kNone;
        ++retries;
        queued = true;
        ticks = talking = 0;
        return Act::kRetry;
    }
};

// One speaker's scripted line. Times count unpaused ticks.
struct SpokenLine
{
    static constexpr int kTickMs = 100;
    // FO3/FNV leave this much silence between a script's lines.
    static constexpr int kGap = 5;
    static constexpr int kWaitLimit = 20;
    static constexpr int kQuietLimit = 15;
    static constexpr int kLineLimit = 900;
    static constexpr int kIdleLimit = 50;
    static constexpr int kMaxRetries = 3;
    static constexpr int kAbsentLimit = 100;

    enum class State { kIdle, kWaiting, kSaid };
    enum class Act { kNone, kSay, kFinish, kForget };

    std::uint32_t topic{};
    std::uint32_t listener{};
    std::uint32_t info{};  // once the line has begun
    State state{ State::kIdle };
    int ticks{};
    int quiet{};
    int retries{};
    int absent{};
    bool heardEnd{};

    // True: say it now. Only a line that follows an ended one waits; one that cuts another short does not.
    // The same topic again while it is still being said is dropped: a GECK result script runs as the line is picked,
    // so a script repeating SayTo every frame (OnTrigger) is stopped by it, but a FO4 fragment runs only once the line
    // begins, and a repeat before then would cut the line and pick the topic's next Say Once INFO (VCG02SunnyBark).
    bool Start(std::uint32_t newTopic, std::uint32_t newListener)
    {
        if (state == State::kSaid && topic == newTopic && listener == newListener) {
            // The script may have moved on to a line this speaker has.
            retries = 0;
            return false;
        }
        const bool wait = heardEnd || state == State::kWaiting;
        // The gap already passed since the last line's end counts.
        const int passed = state == State::kIdle ? ticks : 0;
        *this = {};
        topic = newTopic;
        listener = newListener;
        state = wait ? State::kWaiting : State::kSaid;
        if (wait) ticks = passed;
        return !wait;
    }

    void Heard(std::uint32_t lineTopic, std::uint32_t lineInfo, bool end)
    {
        if (state != State::kSaid || lineTopic != topic) return;
        if (!end) {
            info = lineInfo;
            ticks = quiet = 0;
        } else if (info && lineInfo == info) {
            state = State::kIdle;
            heardEnd = true;
            ticks = 0;
        }
    }

    Act Tick(bool speakerBusy, bool voicePlaying)
    {
        ++ticks;
        if (state == State::kIdle) return ticks > kIdleLimit ? Act::kForget : Act::kNone;
        if (state == State::kWaiting) {
            if ((speakerBusy || ticks < kGap) && ticks < kWaitLimit) return Act::kNone;
            state = State::kSaid;
            ticks = quiet = 0;
            return Act::kSay;
        }
        quiet = voicePlaying ? 0 : quiet + 1;
        if (quiet < kQuietLimit && ticks < kLineLimit) return Act::kNone;
        quiet = ticks = 0;
        if (info) return Act::kFinish;
        return ++retries > kMaxRetries ? Act::kForget : Act::kSay;
    }
};

struct PackageOrder
{
    static constexpr int kTickMs = 16;
    // A script that waits on what the actor does next must not hold it forever.
    static constexpr int kWaitLimit = 180;

    enum class Kind { kEvaluate, kAdd, kRemove };

    Kind kind{};
    std::uint32_t stack{};
    std::uint32_t actor{};
    std::uint32_t package{};
    int ticks{};
};

// Removes and returns the orders whose script is done; each actor's stay in the order they were given.
template <class StackRuns>
std::vector<PackageOrder> TakeDueOrders(std::vector<PackageOrder>& orders, StackRuns&& stackRuns)
{
    std::vector<PackageOrder> due, waiting;
    for (auto& order : orders) {
        const bool behind = std::ranges::any_of(waiting, [&](const PackageOrder& other) { return other.actor == order.actor; });
        const bool wait = behind || (++order.ticks <= PackageOrder::kWaitLimit && stackRuns(order.stack));
        (wait ? waiting : due).push_back(order);
    }
    orders = std::move(waiting);
    return due;
}

// Actor::EvaluatePackage ends the running action before it picks. AIProcess::CheckforNewPackage then takes a package
// with these flags and no duration for finished and spends it for the day, so its end script never runs.
constexpr bool SpentByEvaluation(std::uint32_t packFlags, std::int32_t duration)
{
    constexpr std::uint32_t kMustComplete = 0x4, kOncePerDay = 0x400;
    return (packFlags & kMustComplete) && (packFlags & kOncePerDay) && duration == 0;
}

// A GECK result script runs to its end before a script it starts, so its control changes come first; on Papyrus a
// stage it sets can run before it finishes. The VM hands out stack IDs in increasing order, and a script still
// running with a lower ID than the one that last changed a control started first, so that change stands.
struct ControlWriters
{
    std::array<std::uint32_t, 32> stacks{};

    // The flags this stack may still change; they become its own.
    std::uint32_t Claim(std::uint32_t stack, std::uint32_t flags)
    {
        std::uint32_t allowed{};
        for (std::uint32_t bit = 0; bit < stacks.size(); ++bit) {
            const auto flag = 1u << bit;
            if ((flags & flag) == 0 || stack < stacks[bit]) continue;
            stacks[bit] = stack;
            allowed |= flag;
        }
        return allowed;
    }
};

// Scripted challenges, by the source CHAL EditorID (FO4 has no challenges).
struct Challenge
{
    std::int32_t count{};
    bool completed{};
    bool recurringRemoved{};
    bool operator==(const Challenge&) const = default;
};

using Challenges = std::map<std::string, Challenge>;

// EditorIDs compare case-insensitively, as GECK names do.
inline std::string ChallengeKey(std::string_view name)
{
    std::string key{ name };
    std::ranges::transform(key, key.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return key;
}

// Co-save CHAL: per challenge u16 name length, name bytes, i32 count, u8 completed, u8 recurring removed.
inline std::vector<std::byte> EncodeChallenges(const Challenges& challenges)
{
    std::vector<std::byte> bytes;
    const auto put = [&bytes](const void* data, std::size_t size) {
        const auto* begin = static_cast<const std::byte*>(data);
        bytes.insert(bytes.end(), begin, begin + size);
    };
    for (const auto& [name, challenge] : challenges) {
        const auto length = static_cast<std::uint16_t>(name.size());
        const std::uint8_t completed = challenge.completed, removed = challenge.recurringRemoved;
        put(&length, sizeof(length));
        put(name.data(), length);
        put(&challenge.count, sizeof(challenge.count));
        put(&completed, 1);
        put(&removed, 1);
    }
    return bytes;
}

// False when the record is truncated; the challenges read before that are kept.
inline bool DecodeChallenges(const std::vector<std::byte>& bytes, Challenges& out)
{
    std::size_t at{};
    const auto take = [&](void* target, std::size_t size) {
        if (at + size > bytes.size()) return false;
        std::memcpy(target, bytes.data() + at, size);
        at += size;
        return true;
    };
    while (at < bytes.size()) {
        std::uint16_t length{};
        Challenge challenge;
        std::uint8_t completed{}, removed{};
        std::string name;
        if (!take(&length, sizeof(length))) return false;
        name.resize(length);
        if (!take(name.data(), length) || !take(&challenge.count, sizeof(challenge.count)) || !take(&completed, 1) ||
            !take(&removed, 1)) {
            return false;
        }
        challenge.completed = completed != 0;
        challenge.recurringRemoved = removed != 0;
        out[name] = challenge;
    }
    return true;
}

// ---- Fatigue (FO4 has no FNV fatigue pool) ----
// FNV GMST defaults, read from the Setting initializers in the FNV Geck.exe: fAVDFatigueBase 90,
// fAVDFatigueEnduranceMult 20, fAVDFatigueLevelMult 10 (the NPC variants are the same).
inline float DerivedFatigue(float endurance, float level)
{
    return 90.0F + 20.0F * endurance + 10.0F * level;
}

// Fallout3.exe Actor::UpdateFatigue (0x7F1DE0) restores (AV * 10 * fFatigueReturnMult + fFatigueReturnBase) per
// second; the defaults are 0 and 1, so one point a second.
inline constexpr float kFatigueReturnPerSecond = 1.0F;

struct Fatigue
{
    float modifier{};    // base fatigue change (GECK ModAV / SetAV)
    float damage{};      // base - current; negative after ForceAV above the base
    float stampHours{};  // Calendar hours passed when damage was last regenerated
    std::uint32_t knockedOut{};
};

// Regenerates damage over the game seconds since the stamp.
inline void Regenerate(Fatigue& fatigue, float hoursPassed, float timeScale)
{
    const float seconds = timeScale > 0.0F ? (hoursPassed - fatigue.stampHours) * 3600.0F / timeScale : 0.0F;
    fatigue.stampHours = hoursPassed;
    if (seconds > 0.0F && fatigue.damage > 0.0F) fatigue.damage = std::max(0.0F, fatigue.damage - seconds * kFatigueReturnPerSecond);
}

// ---- Disposition (FO4 has none; conversions read it as relationship rank) ----
// Fallout 4's relationship rank for a disposition: 50 is neutral, 12.5 a rank.
inline std::int32_t DispositionRank(std::int32_t disposition)
{
    const double rank = (disposition - 50) / 12.5;
    return static_cast<std::int32_t>(std::clamp(rank < 0 ? -std::floor(-rank + 0.5) : std::floor(rank + 0.5), -4.0, 4.0));
}

// ---- Named registrations (SayToDone: speaker FormID -> receiving script) ----
using NamedIds = std::map<std::uint32_t, std::string>;

// Co-save: per entry u32 id, u16 name length, name bytes.
inline std::vector<std::byte> EncodeNamedIds(const NamedIds& entries)
{
    std::vector<std::byte> bytes;
    const auto put = [&bytes](const void* data, std::size_t size) {
        const auto* begin = static_cast<const std::byte*>(data);
        bytes.insert(bytes.end(), begin, begin + size);
    };
    for (const auto& [id, name] : entries) {
        const auto length = static_cast<std::uint16_t>(name.size());
        put(&id, sizeof(id));
        put(&length, sizeof(length));
        put(name.data(), length);
    }
    return bytes;
}

// Calls add(id, name) per entry; false when the record is truncated.
template <class Add>
bool DecodeNamedIds(const std::vector<std::byte>& bytes, Add&& add)
{
    std::size_t at{};
    const auto take = [&](void* target, std::size_t size) {
        if (at + size > bytes.size()) return false;
        std::memcpy(target, bytes.data() + at, size);
        at += size;
        return true;
    };
    while (at < bytes.size()) {
        std::uint32_t id{};
        std::uint16_t length{};
        if (!take(&id, sizeof(id)) || !take(&length, sizeof(length))) return false;
        std::string name(length, '\0');
        if (!take(name.data(), length)) return false;
        add(id, std::move(name));
    }
    return true;
}

// BSIMusicType flags.
inline constexpr std::uint32_t kPlaysOneSelection = 0x1;
inline constexpr std::uint32_t kAbruptTransition = 0x2;
inline constexpr std::uint32_t kMusicRemovalQueued = 0x10;

// The flags a type plays with when a script played it. A type with Abrupt Transition was made for scripts (the
// converter's PlayMusic-only types, as FO4's MUSSpecial ones) and plays as its record says, so music FNV marks to loop
// loops until the next PlayMusic. Location and combat types fade in; a script gets one selection of them, as GECK
// PlayMusic plays FO3's DefaultBattle and DefaultExplore folders.
constexpr std::uint32_t ScriptedMusicFlags(std::uint32_t a_flags)
{
    return a_flags & kAbruptTransition ? a_flags : a_flags | kPlaysOneSelection;
}

// Whether a music update ended the scripted selection: the update itself queued the type's removal. A removal queued
// before it came from another Remove of the same type (combat music ending): that takes one of its stack entries and
// the scripted one stays.
constexpr bool ScriptedSelectionEnded(std::uint32_t a_flagsBefore, std::uint32_t a_flagsAfter)
{
    return !(a_flagsBefore & kMusicRemovalQueued) && (a_flagsAfter & kMusicRemovalQueued);
}
}

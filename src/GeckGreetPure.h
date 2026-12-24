#pragma once

#include <cstdint>

// The game-free rules of GeckGreet.cpp: when a spent force greet is back, and when a greeter standing by the player is
// nudged.
namespace fusionpapyrus::geck::greet::pure {
// A spent greet is back once the player is this far from its speaker.
inline constexpr float kClearDistance = 1500.0F;
// A greeter this close to the player for kNudgeTicks ticks with no conversation is activated. 8 s: after ForceGreetRetry
// (GeckPure.h) has queued a dropped greeting again three times.
inline constexpr float kNudgeReach = 320.0F;
inline constexpr std::uint32_t kNudgeTicks = 16;
inline constexpr std::uint32_t kTickMs = 500;
// Latch::day of a greet spent until the player has left.
inline constexpr std::int32_t kUntilAway = -1;

// A spent force greet: its latch global, its speaker and, for a Once Per Day package, the game day it was spent.
struct Latch
{
    std::uint32_t global{};
    std::uint32_t speaker{};
    std::int32_t day{ kUntilAway };
};

// Where the speaker is against the player. An unloaded speaker is away.
struct Where
{
    bool loaded{};
    float distance{};
    bool sameCell{};
    bool interior{};  // the speaker's or the player's cell
    bool talking{};
};

inline bool Cleared(const Latch& a_latch, std::int32_t a_today, const Where& a_where)
{
    if (a_latch.day != kUntilAway) return a_today > a_latch.day;
    if (!a_where.loaded) return true;
    if (a_where.talking) return false;
    return a_where.distance > kClearDistance || (!a_where.sameCell && a_where.interior);
}

// One run of a greeter's force greet: idle ticks next to the player, and whether it was nudged.
struct Nudge
{
    std::uint32_t idle{};
    bool done{};
};

// True on the tick the greeter is to be activated: once per run.
inline bool Tick(Nudge& a_nudge, bool a_idleByPlayer)
{
    if (a_nudge.done) return false;
    a_nudge.idle = a_idleByPlayer ? a_nudge.idle + 1 : 0;
    a_nudge.done = a_nudge.idle >= kNudgeTicks;
    return a_nudge.done;
}
}

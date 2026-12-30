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

// A greeter keeps its package from the greeting's first line until the talk is over.
struct Hold
{
    std::uint32_t quiet{};
    std::uint32_t closed{};
};
// The dialogue menu opens a moment after a spoken greeting.
inline constexpr std::uint32_t kQuietTicks = 3;
// 60 s: an actor whose line's end got lost counts as talking for good.
inline constexpr std::uint32_t kClosedTicks = 120;

inline bool Over(Hold& a_hold, bool a_loaded, bool a_menu, bool a_talking)
{
    a_hold.quiet = a_menu || a_talking ? 0 : a_hold.quiet + 1;
    a_hold.closed = a_menu ? 0 : a_hold.closed + 1;
    return !a_loaded || a_hold.quiet >= kQuietTicks || a_hold.closed >= kClosedTicks;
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

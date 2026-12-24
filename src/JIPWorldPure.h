#pragma once

// Game-free helpers behind the Fusion:JIP world natives (src/JIPWorld.cpp), so tests/ can check them on the host.
// Behaviour follows JIP LN NVSE's documented/observable semantics; the code is our own.
#include <cstdint>
#include <optional>
#include <unordered_map>

namespace fusionpapyrus::jip::world::pure {

// Fallout 3 / New Vegas havok collision layers (nif.xml Fallout3Layer order) -> Fallout 4 COL_LAYER values. The two
// lists agree up to 28; FO4 inserted ClutterLarge/StairHelper and moved the pick layers. -1: no such FNV layer.
inline int Fo4Layer(int a_fnvLayer)
{
    if (a_fnvLayer >= 0 && a_fnvLayer <= 28) return a_fnvLayer;
    switch (a_fnvLayer) {
    case 29: return 32;  // DEADBIP
    case 30: return 30;  // CHARCONTROLLER
    case 31: return 34;  // AVOIDBOX
    case 32: return 35;  // COLLISIONBOX
    case 33: return 36;  // CAMERASPHERE
    case 34: return 37;  // DOORDETECTION
    case 35: return 39;  // CAMERAPICK
    case 36: return 40;  // ITEMPICK
    case 37: return 41;  // LINEOFSIGHT
    case 38: return 42;  // PATHPICK
    case 39: return 43;  // CUSTOMPICK1
    case 40: return 44;  // CUSTOMPICK2
    case 41: return 45;  // SPELLEXPLOSION
    case 42: return 46;  // DROPPINGPICK
    default: return -1;
    }
}

constexpr std::uint64_t Bit(int a_layer) { return std::uint64_t{ 1 } << a_layer; }

// FO4 layers a ray of this FNV layer hits. Rays that stand for projectiles, sight, weapons, the crosshair and item
// picks see actors as well as world geometry; path / dropping / terrain rays see world geometry only. Unknown ids
// (JIP scripts pass values past FNV's 42, e.g. 54 for the crosshair) take the actor-seeing set.
inline std::uint64_t PickMask(int a_fnvLayer)
{
    constexpr std::uint64_t world = Bit(1) | Bit(2) | Bit(4) | Bit(9) | Bit(10) | Bit(13) | Bit(17) | Bit(20) | Bit(29);
    constexpr std::uint64_t actors = Bit(8) | Bit(30) | Bit(32);
    switch (a_fnvLayer) {
    case 1: case 2: case 13: case 17: case 38: case 39: case 40: case 42:
        return world;
    default:
        return world | actors;
    }
}

// FNV's GetPCDetectionState: 0 hidden, 1 caution, 2 detected, 3 danger. From the highest detection level any actor
// has against the player, how many have line of sight, and whether the player is in combat.
inline int DetectionState(int a_highestLevel, std::uint32_t a_losCount, bool a_inCombat)
{
    if (a_inCombat) return 3;
    if (a_highestLevel <= 0) return 0;
    return a_losCount > 0 ? 2 : 1;
}

// FNV difficulty 0..4 (very easy .. very hard) is FO4's 0..4.
inline std::optional<int> Difficulty(int a_value)
{
    if (a_value < 0 || a_value > 4) return std::nullopt;
    return a_value;
}

// FO4 treats a projectile timer of 0 as "no timer", JIP's 0 means detonate now.
inline float DetonationTimer(float a_seconds) { return a_seconds > 0.0f ? a_seconds : 0.001f; }

template <class T>
constexpr T WithBits(T a_flags, T a_mask, bool a_on)
{
    return a_on ? static_cast<T>(a_flags | a_mask) : static_cast<T>(a_flags & ~a_mask);
}

// JIP's package flag id (an FNV PKDT general-flag bit) -> the Fallout 4 packFlags mask, 0 when FO4 has no such flag.
// The shared bits are the porting tool's. FNV 26 Continue
// During Combat has no FO4 flag there (FO4's Ignore Combat 0x100000 is a different flag), so it maps to nothing too.
inline std::uint32_t Fo4PackageFlag(int a_fnvBit)
{
    if (a_fnvBit < 0 || a_fnvBit > 31) return 0;
    constexpr std::uint32_t same = 0x002606C5u | 0x2000u | 0x00800000u | 0x08000000u;
    const std::uint32_t bit = 1u << a_fnvBit;
    if (same & bit) return bit;
    return 0;
}

// IsAnimPlayingEx category 2 (movement): JIP sub types 1 forward, 2 back, 3 left, 4 right, 5 jump; flag 1 = the fast
// (run) groups. FO4 has no FNV animation groups, so the group is read from the actor's state: horizontal speed along
// its heading, running/sprinting, airborne. 0 = no movement group.
struct Motion
{
    float forward{ 0.0f };  // units/s along the heading
    float right{ 0.0f };
    bool fast{ false };
    bool airborne{ false };
};

constexpr float kMinMoveSpeed = 10.0f;

inline int MovementSubType(const Motion& a_motion)
{
    if (a_motion.airborne) return 5;
    const float f = a_motion.forward < 0.0f ? -a_motion.forward : a_motion.forward;
    const float r = a_motion.right < 0.0f ? -a_motion.right : a_motion.right;
    if (f < kMinMoveSpeed && r < kMinMoveSpeed) return 0;
    if (f >= r) return a_motion.forward > 0.0f ? 1 : 2;
    return a_motion.right > 0.0f ? 4 : 3;
}

// Dodge (flag 2) and turn-in-place (flag 4) groups have no FO4 state, and categories other than movement read false.
inline bool AnimPlaying(int a_category, int a_subType, int a_flags, const Motion& a_motion)
{
    if (a_category != 2) return false;
    const int playing = MovementSubType(a_motion);
    const int playingFlags = playing != 5 && a_motion.fast ? 1 : 0;
    return playing != 0 && (a_subType == 0 || a_subType == playing) && (a_flags == 0 || (playingFlags & a_flags) != 0);
}

// GetPCFastTravelled: per caller, 1 once after each fast travel since the caller last asked; a caller's first call
// registers it and reads 0 (JIP keeps an informed set that a fast travel clears).
class FastTravelInformed
{
public:
    bool Query(std::uint32_t a_caller, std::uint64_t a_travels)
    {
        auto [it, added] = seen_.try_emplace(a_caller, a_travels);
        if (added || it->second == a_travels) return false;
        it->second = a_travels;
        return true;
    }
    void Clear() { seen_.clear(); }

private:
    std::unordered_map<std::uint32_t, std::uint64_t> seen_;
};

}

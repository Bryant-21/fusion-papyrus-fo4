#pragma once

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <map>
#include <set>
#include <string_view>

// Game-free helpers of src/JIPActor2.cpp (JIP LN gamepad and actor-physics commands).
namespace fusionpapyrus::jip::actor2 {
inline constexpr int kStickDeadZone = 7849;  // XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE

// -1..1 with a per-axis dead zone, rescaled so the edge of the dead zone reads 0.
inline float StickValue(std::int16_t a_raw, int a_deadZone = kStickDeadZone)
{
    const float magnitude = std::abs(static_cast<float>(a_raw));
    if (magnitude <= static_cast<float>(a_deadZone)) return 0.0f;
    const float scaled = std::min(1.0f, (magnitude - static_cast<float>(a_deadZone)) / (32767.0f - static_cast<float>(a_deadZone)));
    return a_raw < 0 ? -scaled : scaled;
}

inline float TriggerValue(std::uint8_t a_raw) { return static_cast<float>(a_raw) / 255.0f; }

// "x" / "Y" / "z" -> 0..2, anything else -1.
inline int AxisIndex(std::string_view a_axis)
{
    if (a_axis.empty()) return -1;
    switch (std::tolower(static_cast<unsigned char>(a_axis.front()))) {
    case 'x': return 0;
    case 'y': return 1;
    case 'z': return 2;
    default: return -1;
    }
}

// FNV scripts read and write character velocity in its Havok unit (7 game units, 0.1 m); Fallout 4's Havok unit is the meter.
inline constexpr float kScriptVelocityPerMeterSecond = 10.0f;
inline float ScriptToMetersPerSecond(float a_value) { return a_value / kScriptVelocityPerMeterSecond; }
inline float MetersPerSecondToScript(float a_value) { return a_value * kScriptVelocityPerMeterSecond; }

// Compass heading in degrees (0 = +Y, clockwise) -> world X, Y components of a unit vector.
inline void HeadingVector(float a_degrees, float& a_x, float& a_y)
{
    constexpr float kDegToRad = 3.14159265358979f / 180.0f;
    a_x = std::sin(a_degrees * kDegToRad);
    a_y = std::cos(a_degrees * kDegToRad);
}

// Fraction of an actor's height below the water surface, 0..1.
inline float WaterImmersion(float a_waterHeight, float a_feetZ, float a_height)
{
    if (a_height <= 0.0f) return 0.0f;
    return std::clamp((a_waterHeight - a_feetZ) / a_height, 0.0f, 1.0f);
}

// Actors barred from starting combat: with every target (target 0) or with one specific target.
class CombatBlocks
{
public:
    void Set(std::uint32_t a_actor, std::uint32_t a_target, bool a_blocked)
    {
        if (a_blocked) {
            m_blocks[a_actor].insert(a_target);
        } else if (a_target == 0) {
            m_blocks.erase(a_actor);
        } else if (const auto it = m_blocks.find(a_actor); it != m_blocks.end()) {
            it->second.erase(a_target);
            if (it->second.empty()) m_blocks.erase(it);
        }
    }

    bool Blocked(std::uint32_t a_actor, std::uint32_t a_target) const
    {
        const auto it = m_blocks.find(a_actor);
        return it != m_blocks.end() && (it->second.contains(0) || it->second.contains(a_target));
    }

private:
    std::map<std::uint32_t, std::set<std::uint32_t>> m_blocks;
};

// Actors whose VATS targetability is forced off (SetVATSTargetable 0); setting it back removes them.
class VatsBlocks
{
public:
    void Set(std::uint32_t a_actor, bool a_targetable)
    {
        if (a_targetable) m_blocked.erase(a_actor);
        else m_blocked.insert(a_actor);
    }

    bool Blocked(std::uint32_t a_actor) const { return m_blocked.contains(a_actor); }

private:
    std::set<std::uint32_t> m_blocked;
};
}
